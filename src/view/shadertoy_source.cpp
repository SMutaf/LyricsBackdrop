#include "view/shadertoy_source.h"

#include "view/theme_loader.h"

#include <QMutex>
#include <QHash>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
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
    vec4 lw_tint;
    vec4 lw_options;
    vec4 lw_scene;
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

QByteArray withParts(const QByteArray& source, const QString& folder) {
    if (!source.contains("#include")) {
        return source;
    }

    static const QRegularExpression asks(
        QStringLiteral("^\\s*#include\\s+\"([A-Za-z0-9_]+\\.glsl)\"\\s*$"));

    const QList<QByteArray> lines = source.split('\n');
    QByteArray whole;
    for (qsizetype at = 0; at < lines.size(); ++at) {
        const QRegularExpressionMatch asked = asks.match(QString::fromUtf8(lines.at(at)));
        QFile part(asked.hasMatch() ? QDir(folder).filePath(asked.captured(1)) : QString{});
        if (asked.hasMatch() && part.open(QIODevice::ReadOnly)) {
            whole += "#line 1\n" + part.readAll() + "\n#line " + QByteArray::number(at + 2) + '\n';
            continue;
        }
        whole += lines.at(at);
        if (at + 1 < lines.size()) {
            whole += '\n';
        }
    }
    return whole;
}

int linesAhead() {
    // The #line directive makes the shader's own first line line one, so
    // nothing has to be taken off; kept so that a caller need not know.
    return 0;
}

namespace {

#ifdef LW_HAS_SHADER_BAKER
// What a device draws with, in the order worth trying.
QList<QShaderBaker::GeneratedShader> targetsFor(Device device) {
    const QShaderBaker::GeneratedShader spirv{QShader::SpirvShader, QShaderVersion(100)};
    const QShaderBaker::GeneratedShader hlsl{QShader::HlslShader, QShaderVersion(50)};
    const QShaderBaker::GeneratedShader msl{QShader::MslShader, QShaderVersion(12)};
    const QList<QShaderBaker::GeneratedShader> glsl = {
        {QShader::GlslShader, QShaderVersion(150)},
        {QShader::GlslShader, QShaderVersion(120)},
        {QShader::GlslShader, QShaderVersion(100, QShaderVersion::GlslEs)},
    };

    switch (device) {
    case Device::Direct3D:
        return {hlsl};
    case Device::Vulkan:
        return {spirv};
    case Device::OpenGL:
        return glsl;
    case Device::Metal:
        return {msl};
    case Device::Any:
        break;
    }

    // Everything Qt might be drawing with on any machine this runs on.
    QList<QShaderBaker::GeneratedShader> all{spirv, hlsl};
    all.append(glsl);
    all.append(msl);
    return all;
}
#endif

// The shaders baked while the application was built, by the fingerprint of
// the source they were baked from. Read once: there are a handful.
const QHash<QByteArray, QShader>& shipped() {
    static const QHash<QByteArray, QShader> all = [] {
        QHash<QByteArray, QShader> found;
        const QDir dir(QStringLiteral(":/lw/shadertoy_baked"));
        for (const QString& name : dir.entryList({QStringLiteral("*.qsb")}, QDir::Files)) {
            QFile file(dir.filePath(name));
            if (!file.open(QIODevice::ReadOnly)) {
                continue;
            }
            const QByteArray bytes = file.readAll();
            constexpr qsizetype kPrint = 20;
            if (bytes.size() <= kPrint) {
                continue;
            }
            const QShader shader = QShader::fromSerialized(bytes.mid(kPrint));
            if (shader.isValid()) {
                found.insert(bytes.left(kPrint), shader);
            }
        }
        return found;
    }();
    return all;
}

// Whether a shader baked for every device has the one in use.
bool hasFor(const QShader& shader, Device device) {
    for (const QShaderKey& made : shader.availableShaders()) {
        switch (device) {
        case Device::Direct3D:
            if (made.source() == QShader::HlslShader) return true;
            break;
        case Device::Vulkan:
            if (made.source() == QShader::SpirvShader) return true;
            break;
        case Device::OpenGL:
            if (made.source() == QShader::GlslShader) return true;
            break;
        case Device::Metal:
            if (made.source() == QShader::MslShader) return true;
            break;
        case Device::Any:
            return true;
        }
    }
    return false;
}

}  // namespace

Baked baked(const QByteArray& wrappedSource, Device device) {
    // Baking is the slow part of a shader: a fifth of a second or more for
    // the bigger ones. Kept, so it is paid once a run rather than every
    // time a card or the preview is drawn. The render threads of several
    // windows can ask at once, hence the lock.
    static QMutex lock;
    static QHash<QByteArray, Baked> kept;

    const QByteArray key = QCryptographicHash::hash(wrappedSource, QCryptographicHash::Sha1)
                           + QByteArray::number(static_cast<int>(device));
    {
        const QMutexLocker locked(&lock);
        const auto found = kept.constFind(key);
        if (found != kept.constEnd()) {
            return found.value();
        }
    }

    Baked result;

    // One that came with the application, baked when it was built.
    const auto ready = shipped().constFind(
        QCryptographicHash::hash(wrappedSource, QCryptographicHash::Sha1));
    if (ready != shipped().constEnd() && hasFor(ready.value(), device)) {
        result.shader = ready.value();
        const QMutexLocker locked(&lock);
        kept.insert(key, result);
        return result;
    }

#ifdef LW_HAS_SHADER_BAKER
    // Each target is baked on its own and the ones that came out are put
    // together. Asked for all at once, one that cannot be made -- the
    // oldest GLSL cannot loop the way many of these shaders do -- took the
    // rest down with it, and a shader came out with nothing in it but the
    // SPIR-V, which no device draws: built, and blank.
    const QList<QShaderBaker::GeneratedShader> targets = targetsFor(device);

    QStringList problems;
    for (const QShaderBaker::GeneratedShader& target : targets) {
        QShaderBaker baker;
        baker.setSourceString(wrappedSource, QShader::FragmentStage);
        baker.setGeneratedShaders({target});
        baker.setGeneratedShaderVariants({QShader::StandardShader});

        const QShader one = baker.bake();
        const QShaderKey shaderKey(target.first, target.second);
        if (!one.isValid() || !one.availableShaders().contains(shaderKey)) {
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
            result.shader.setShader(shaderKey, one.shader(shaderKey));
            result.shader.setResourceBindingMap(shaderKey, one.nativeResourceBindingMap(shaderKey));
            result.shader.setSeparateToCombinedImageSamplerMappingList(
                shaderKey, one.separateToCombinedImageSamplerMappingList(shaderKey));
            result.shader.setNativeShaderInfo(shaderKey, one.nativeShaderInfo(shaderKey));
        }
    }

    // Something a device draws. SPIR-V alone counts only for Vulkan: for
    // the rest it is what the others are made from, not something to draw.
    bool drawable = false;
    if (result.shader.isValid()) {
        for (const QShaderKey& made : result.shader.availableShaders()) {
            if (made.source() != QShader::SpirvShader || device == Device::Vulkan) {
                drawable = true;
            }
        }
    }
    if (!drawable) {
        result.shader = QShader();
        problems.removeAll(QString{});
        result.error = problems.isEmpty() ? QStringLiteral("the shader would not compile")
                                          : problems.first();
    }
#else
    Q_UNUSED(wrappedSource)
    Q_UNUSED(device)
    result.error = QStringLiteral("this build has no shader compiler (Qt Shader Tools)");
#endif

    {
        const QMutexLocker locked(&lock);
        kept.insert(key, result);
    }
    return result;
}

}  // namespace lw::view::shadertoy
