#include "view/shadertoy_source.h"

#include "view/theme_loader.h"

#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QRegularExpression>
#include <QStringList>

#ifdef LW_HAS_SHADER_BAKER
#include <rhi/qshaderbaker.h>
#endif

namespace lw::view::shadertoy {
namespace {

const QString kBuiltin = QStringLiteral("builtin:");

// What Shadertoy declares ahead of every shader, laid out as the constants
// in the header say. The two of ours are prefixed so they cannot clash
// with a name a shader uses.
const char* const kAhead = R"(#version 440

layout(location = 0) out vec4 lw_fragColor;

layout(std140, binding = 0) uniform lw_buf {
    vec3 iResolution;
    float iTime;
    vec4 iMouse;
    float iTimeDelta;
    int iFrame;
    float iFrameRate;
    float iSampleRate;
    vec4 iDate;
    vec3 iChannelResolution[4];
    float lw_flipY;
    float lw_additive;
    float lw_buffer;
    float lw_seeThrough;
    float iChannelTime[4];
    vec4 lw_drums;
};

layout(binding = 1) uniform sampler2D iChannel0;
layout(binding = 2) uniform sampler2D iChannel1;
layout(binding = 3) uniform sampler2D iChannel2;
layout(binding = 4) uniform sampler2D iChannel3;

#line 1
)";

// And the main that calls the shader's own.
//
// Shadertoy counts pixels up from the bottom of the screen, which is where
// OpenGL starts; everything else starts at the top, and is turned over.
// What comes out is opaque, as it is on Shadertoy, unless the layer asks
// to be added as light: then it has no alpha, and the scene adds it. A
// buffer -- drawn for another pass to read, not for the screen -- keeps
// what the shader wrote as it is, past one and with its alpha, as
// Shadertoy's float buffers do.
const char* const kAfter = R"(

void main() {
    vec2 lw_coord = gl_FragCoord.xy;
    if (lw_flipY > 0.5) {
        lw_coord.y = iResolution.y - lw_coord.y;
    }

    vec4 lw_colour = vec4(0.0, 0.0, 0.0, 1.0);
    mainImage(lw_colour, lw_coord);

    if (lw_buffer > 0.5) {
        lw_fragColor = lw_colour;
        return;
    }

    if (lw_seeThrough > 0.5 && lw_additive < 0.5) {
        float lw_cover = clamp(lw_colour.a, 0.0, 1.0);
        lw_fragColor = vec4(clamp(lw_colour.rgb, 0.0, 1.0) * lw_cover, lw_cover);
        return;
    }
    lw_fragColor = vec4(clamp(lw_colour.rgb, 0.0, 1.0), lw_additive > 0.5 ? 0.0 : 1.0);
}
)";

}  // namespace

QString pathOf(const QString& setting) {
    const QString trimmed = setting.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }

    if (trimmed.startsWith(kBuiltin)) {
        return QStringLiteral(":/lw/shadertoy/%1.glsl").arg(trimmed.mid(kBuiltin.size()));
    }

    if (QFileInfo(trimmed).isAbsolute()) {
        return trimmed;
    }

    const QString beside = ThemeLoader::userDirectory();
    return beside.isEmpty() ? trimmed : QDir(beside).filePath(trimmed);
}

QByteArray wrapped(const QByteArray& mainImageSource) {
    QByteArray source(kAhead);
    source += mainImageSource;
    source += kAfter;
    return source;
}

int linesAhead() {
    // The #line directive makes the shader's own first line line one, so
    // nothing has to be taken off; kept so that a caller need not know.
    return 0;
}

Baked baked(const QByteArray& wrappedSource) {
    Baked result;

#ifdef LW_HAS_SHADER_BAKER
    // Everything Qt might be drawing with on any machine this runs on.
    //
    // Each is baked on its own and the ones that came out are put
    // together. Asked for all at once, one that cannot be made -- the
    // oldest GLSL cannot loop the way many of these shaders do -- took the
    // rest down with it, and a shader came out with nothing in it but the
    // SPIR-V, which no device draws: built, and blank.
    const QList<QShaderBaker::GeneratedShader> targets = {
        {QShader::SpirvShader, QShaderVersion(100)},
        {QShader::HlslShader, QShaderVersion(50)},
        {QShader::GlslShader, QShaderVersion(150)},
        {QShader::GlslShader, QShaderVersion(120)},
        {QShader::GlslShader, QShaderVersion(100, QShaderVersion::GlslEs)},
        {QShader::MslShader, QShaderVersion(12)},
    };

    QStringList problems;
    for (const QShaderBaker::GeneratedShader& target : targets) {
        QShaderBaker baker;
        baker.setSourceString(wrappedSource, QShader::FragmentStage);
        baker.setGeneratedShaders({target});
        baker.setGeneratedShaderVariants({QShader::StandardShader});

        const QShader one = baker.bake();
        const QShaderKey key(target.first, target.second);
        if (!one.isValid() || !one.availableShaders().contains(key)) {
            problems.append(baker.errorMessage().trimmed());

            // Not even SPIR-V: the shader itself is wrong, and every other
            // target would say the same thing again.
            if (target.first == QShader::SpirvShader) {
                break;
            }
            continue;
        }

        if (!result.shader.isValid()) {
            result.shader = one;
        } else {
            // The code, and with it where the code expects each input:
            // Direct3D and Metal number their slots their own way, and
            // without the map every texture is bound one slot off and
            // reads black.
            result.shader.setShader(key, one.shader(key));
            result.shader.setResourceBindingMap(key, one.nativeResourceBindingMap(key));
            result.shader.setSeparateToCombinedImageSamplerMappingList(
                key, one.separateToCombinedImageSamplerMappingList(key));
            result.shader.setNativeShaderInfo(key, one.nativeShaderInfo(key));
        }
    }

    // Only the SPIR-V is no shader at all: it is what the others are made
    // from, not something a device draws.
    const bool drawable =
        result.shader.isValid() &&
        result.shader.availableShaders().size() > 1;
    if (!drawable) {
        result.shader = QShader();
        problems.removeAll(QString{});
        result.error = problems.isEmpty() ? QStringLiteral("the shader would not compile")
                                          : problems.first();
    }
#else
    Q_UNUSED(wrappedSource)
    result.error = QStringLiteral("this build has no shader compiler (Qt Shader Tools)");
#endif

    return result;
}

}  // namespace lw::view::shadertoy
