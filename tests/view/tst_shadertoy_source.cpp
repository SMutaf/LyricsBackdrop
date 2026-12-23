#include "view/shadertoy_source.h"
#include "view/theme_loader.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QFileInfo>
#include <QObject>
#include <QString>
#include <QTest>

#ifdef Q_OS_WIN
#include <d3dcompiler.h>
#endif

namespace shadertoy = lw::view::shadertoy;

namespace {

[[nodiscard]] QByteArray builtin(const char* name) {
    const QString path = shadertoy::pathOf(QStringLiteral("builtin:%1").arg(QString::fromUtf8(name)));
    QFile file(path);
    return file.open(QIODevice::ReadOnly)
               ? shadertoy::withParts(file.readAll(), QFileInfo(path).path()) : QByteArray{};
}

// Whether this build can compile a shader at all. Without Qt Shader Tools
// it cannot, and says so rather than failing.
[[nodiscard]] bool canBake() {
    return !shadertoy::baked(shadertoy::wrapped("void mainImage(out vec4 c, in vec2 p) "
                                                "{ c = vec4(1.0); }"))
                .error.contains(QStringLiteral("no shader compiler"));
}

}  // namespace

// Turning a shader written for Shadertoy into one the graphics device runs:
// where its file is, what is put around it, and what comes of a shader
// that does not build.
class TestShadertoySource : public QObject {
    Q_OBJECT

private slots:
    void findsTheShaderItIsAskedFor();
    void putsShadertoysDeclarationsAroundTheShader();
    void comesWithShadersThatBuild();
    void putsInThePartsAShaderAsksFor();
    void buildsAShaderThatUsesWhatShadertoyGives();
    void saysWhereAShaderWentWrong();
    void bakesForTheDeviceInUseAndKeepsIt();
    void comesWithItsShadersAlreadyBaked();
};

void TestShadertoySource::findsTheShaderItIsAskedFor() {
    QCOMPARE(shadertoy::pathOf(QStringLiteral("builtin:spectrum")),
             QStringLiteral(":/lw/shadertoy/spectrum.glsl"));
    QVERIFY(QFile::exists(shadertoy::pathOf(QStringLiteral("builtin:spectrum"))));
    QVERIFY(QFile::exists(shadertoy::pathOf(QStringLiteral("builtin:pulse"))));
    QVERIFY(QFile::exists(shadertoy::pathOf(QStringLiteral("builtin:sand_sim"))));

    // A full path is itself.
    const QString absolute = QDir::temp().filePath(QStringLiteral("mine.glsl"));
    QCOMPARE(shadertoy::pathOf(absolute), absolute);

    // A bare name is beside the user's own themes.
    const QString beside = lw::view::ThemeLoader::userDirectory();
    if (!beside.isEmpty()) {
        QCOMPARE(shadertoy::pathOf(QStringLiteral("mine.glsl")),
                 QDir(beside).filePath(QStringLiteral("mine.glsl")));
    }

    QVERIFY(shadertoy::pathOf(QStringLiteral("  ")).isEmpty());
}

void TestShadertoySource::putsShadertoysDeclarationsAroundTheShader() {
    const QByteArray mine = "void mainImage(out vec4 c, in vec2 p) { c = vec4(0.0); }";
    const QByteArray source = shadertoy::wrapped(mine);

    QVERIFY(source.startsWith("#version 440"));
    QVERIFY(source.contains(mine));
    for (const char* name : {"iResolution", "iTime", "iTimeDelta", "iFrame", "iChannel0",
                             "iChannel3", "iMouse", "iDate", "iChannelResolution"}) {
        QVERIFY2(source.contains(name), name);
    }

    // The shader's own text comes before the main that calls it.
    QVERIFY(source.indexOf(mine) < source.indexOf("void main()"));
    QVERIFY(source.contains("mainImage(lw_colour, lw_coord)"));

    // A buffer keeps what was drawn as it is: its switch sits where the
    // item writes it, between the additive switch and the channel times.
    QVERIFY(source.contains("float lw_buffer;"));
    QVERIFY(source.indexOf("lw_additive;") < source.indexOf("lw_buffer;"));
    QVERIFY(source.indexOf("lw_buffer;") < source.indexOf("iChannelTime[4]"));
    QCOMPARE(shadertoy::kBufferAt, shadertoy::kAdditiveAt + 4);
    QVERIFY(shadertoy::kBufferAt + 4 <= shadertoy::kChannelTimeAt);

    // The drums after the channel times, on a vec4's boundary.
    QVERIFY(source.indexOf("iChannelTime[4]") < source.indexOf("vec4 lw_drums;"));
    QCOMPARE(shadertoy::kDrumsAt, shadertoy::kChannelTimeAt + 4 * 16);
    QCOMPARE(shadertoy::kDrumsAt % 16, 0);
    // Then the layer's colour and glow, and its options, each a vec4.
    QVERIFY(source.indexOf("vec4 lw_drums;") < source.indexOf("vec4 lw_tint;"));
    QVERIFY(source.indexOf("vec4 lw_tint;") < source.indexOf("vec4 lw_options;"));
    QCOMPARE(shadertoy::kTintAt, shadertoy::kDrumsAt + 16);
    QCOMPARE(shadertoy::kOptionsAt, shadertoy::kTintAt + 16);
    // And what is round the shader: the song's time, the taskbar, the wallpaper.
    QVERIFY(source.indexOf("vec4 lw_options;") < source.indexOf("vec4 lw_scene;"));
    QCOMPARE(shadertoy::kSceneAt, shadertoy::kOptionsAt + 16);
    QCOMPARE(shadertoy::kUniformBytes, shadertoy::kSceneAt + 16);
}

void TestShadertoySource::comesWithShadersThatBuild() {
    if (!canBake()) {
        QSKIP("this build has no shader compiler");
    }

    for (const char* name : {"spectrum", "pulse", "deep_sea", "orb_glass_sim", "orb_glass", "orb_bubble_sim", "orb_bubble", "orb_metal_sim", "orb_metal", "orb_threads_sim", "orb_threads", "galaxy", "sand_sim", "sand", "field_sim", "field", "synthwave", "ridge_sim", "ridge", "retro_tv", "stage_sim", "cover_lens", "silk", "block_heart", "spiral_sim", "spiral", "sound_sea_sim", "sound_sea"}) {
        const QByteArray code = builtin(name);
        QVERIFY2(!code.isEmpty(), name);

        const shadertoy::Baked baked = shadertoy::baked(shadertoy::wrapped(code));
        QVERIFY2(baked.shader.isValid(), qPrintable(baked.error));
        QVERIFY(baked.error.isEmpty());
        QCOMPARE(baked.shader.stage(), QShader::FragmentStage);

        // And for every device it may be drawn with on this machine and the
        // usual others: a shader missing one of these builds and then draws
        // nothing on the device that wanted it.
        QStringList have;
        for (const QShaderKey& key : baked.shader.availableShaders()) {
            have.append(QStringLiteral("%1/%2").arg(int(key.source())).arg(key.sourceVersion().version()));
        }
        QVERIFY2(baked.shader.availableShaders().contains(
                     QShaderKey(QShader::HlslShader, QShaderVersion(50))),
                 qPrintable(QString::fromUtf8(name) + QStringLiteral(": ") + have.join(u' ')));
        QVERIFY2(baked.shader.availableShaders().contains(
                     QShaderKey(QShader::SpirvShader, QShaderVersion(100))),
                 qPrintable(QString::fromUtf8(name)));

        // A shader that reads a channel needs Direct3D told which slot each
        // one is in: without it every texture is bound one slot off.
        if (code.contains("iChannel")) {
            const QShaderKey hlslKey(QShader::HlslShader, QShaderVersion(50));
            QVERIFY2(!baked.shader.nativeResourceBindingMap(hlslKey).isEmpty(), name);
        }

#ifdef Q_OS_WIN
        // Direct3D compiles the HLSL again when the pipeline is made, and
        // is stricter there than the translator: a shader that reads an
        // `out` before writing it is translated happily and then refused,
        // and draws nothing. Compiled here the way Qt compiles it.
        const QShaderCode hlsl =
            baked.shader.shader(QShaderKey(QShader::HlslShader, QShaderVersion(50)));
        ID3DBlob* bytecode = nullptr;
        ID3DBlob* errors = nullptr;
        const HRESULT result = D3DCompile(hlsl.shader().constData(),
                                          static_cast<SIZE_T>(hlsl.shader().size()),
                                          nullptr,
                                          nullptr,
                                          nullptr,
                                          hlsl.entryPoint().constData(),
                                          "ps_5_0",
                                          0,
                                          0,
                                          &bytecode,
                                          &errors);
        const QString said =
            errors != nullptr
                ? QString::fromUtf8(static_cast<const char*>(errors->GetBufferPointer()),
                                    static_cast<qsizetype>(errors->GetBufferSize()))
                : QString{};
        if (bytecode != nullptr) {
            bytecode->Release();
        }
        if (errors != nullptr) {
            errors->Release();
        }
        QVERIFY2(SUCCEEDED(result), qPrintable(QString::fromUtf8(name) + QStringLiteral(": ") + said));
#endif
    }
}

// Several shaders can share a part, which is put in where they ask for it;
// and a mistake after it is still told by the line in the shader's own file.
void TestShadertoySource::putsInThePartsAShaderAsksFor() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QFile part(folder.filePath(QStringLiteral("shared.glsl")));
    QVERIFY(part.open(QIODevice::WriteOnly));
    part.write("float half_() {\n    return 0.5;\n}\n");
    part.close();

    const QByteArray asks = "#include \"shared.glsl\"\n"
                            "void mainImage(out vec4 c, in vec2 p) {\n"
                            "    c = vec4(half_());\n"
                            "}\n";
    const QByteArray whole = shadertoy::withParts(asks, folder.path());
    QVERIFY(whole.contains("return 0.5;"));
    QVERIFY(!whole.contains("#include"));
    // Put together already, there is nothing left to do.
    QCOMPARE(shadertoy::withParts(whole, folder.path()), whole);

    // One that is not there, or is somewhere else, is left for the compiler
    // to complain of; and a shader that asks for nothing is as it was.
    const QByteArray missing = "#include \"nowhere.glsl\"\n";
    QCOMPARE(shadertoy::withParts(missing, folder.path()), missing);
    const QByteArray outside = "#include \"../shared.glsl\"\n";
    QCOMPARE(shadertoy::withParts(outside, folder.path()), outside);
    const QByteArray plain = "void mainImage(out vec4 c, in vec2 p) { c = vec4(0.0); }";
    QCOMPARE(shadertoy::withParts(plain, folder.path()), plain);

    if (!canBake()) {
        QSKIP("this build has no shader compiler");
    }
    QVERIFY(shadertoy::baked(shadertoy::wrapped(whole)).shader.isValid());

    QByteArray wrong = asks;
    wrong.replace("vec4(half_())", "vec4(quarter_())");
    const shadertoy::Baked baked =
        shadertoy::baked(shadertoy::wrapped(shadertoy::withParts(wrong, folder.path())));
    QVERIFY(!baked.shader.isValid());
    QVERIFY2(baked.error.contains(QStringLiteral(":3:")), qPrintable(baked.error));
}

void TestShadertoySource::buildsAShaderThatUsesWhatShadertoyGives() {
    if (!canBake()) {
        QSKIP("this build has no shader compiler");
    }

    // Written the way shaders on Shadertoy are: every input it gives,
    // texelFetch on the sound, and a precision line a browser needs.
    const QByteArray code = R"(
precision highp float;
void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    float fft = texelFetch(iChannel0, ivec2(int(uv.x * 512.0), 0), 0).x;
    float wave = texture(iChannel0, vec2(uv.x, 0.75)).x;
    float t = iTime + iTimeDelta + float(iFrame) * 0.0 + iDate.w * 0.0;
    vec3 c = vec3(fft, wave, 0.5 + 0.5 * sin(t)) + texture(iChannel1, uv).rgb;
    fragColor = vec4(c * step(0.0, iMouse.x + 1.0) * iChannelResolution[0].x / 512.0, 1.0);
}
)";

    const shadertoy::Baked baked = shadertoy::baked(shadertoy::wrapped(code));
    QVERIFY2(baked.shader.isValid(), qPrintable(baked.error));
}

void TestShadertoySource::saysWhereAShaderWentWrong() {
    if (!canBake()) {
        QSKIP("this build has no shader compiler");
    }

    // Line three of the shader's own text has no such thing in it.
    const QByteArray broken = "void mainImage(out vec4 c, in vec2 p) {\n"
                              "    c = vec4(1.0);\n"
                              "    c.rgb += nothingCalledThis;\n"
                              "}\n";

    const shadertoy::Baked baked = shadertoy::baked(shadertoy::wrapped(broken));
    QVERIFY(!baked.shader.isValid());
    QVERIFY(!baked.error.isEmpty());

    // The line is the line in the file, not in what was wrapped round it.
    QVERIFY2(baked.error.contains(QStringLiteral(":3:")), qPrintable(baked.error));
}

void TestShadertoySource::bakesForTheDeviceInUseAndKeepsIt() {
    if (!canBake()) {
        QSKIP("this build has no shader compiler");
    }

    const QByteArray source = shadertoy::wrapped(
        "void mainImage(out vec4 fragColor, in vec2 fragCoord) {\n"
        "    fragColor = vec4(fragCoord.x / iResolution.x, 0.3, 0.6, 1.0);\n"
        "}\n");

    // Direct3D's alone: the other five would only be thrown away.
    const shadertoy::Baked forDirect3D = shadertoy::baked(source, shadertoy::Device::Direct3D);
    QVERIFY2(forDirect3D.shader.isValid(), qPrintable(forDirect3D.error));
    const QList<QShaderKey> made = forDirect3D.shader.availableShaders();
    QCOMPARE(made.size(), 1);
    QCOMPARE(made.first().source(), QShader::HlslShader);

    // And the same again is the one already made, not another bake.
    QElapsedTimer clock;
    clock.start();
    const shadertoy::Baked again = shadertoy::baked(source, shadertoy::Device::Direct3D);
    QVERIFY(clock.elapsed() < 20);
    QCOMPARE(again.shader, forDirect3D.shader);
}

// The shaders that come with the application are baked while it is built,
// so that choosing one never waits on the compiler: asked for, each is
// there at once, for every device, and the same as baking it would give.
void TestShadertoySource::comesWithItsShadersAlreadyBaked() {
    if (!canBake()) {
        QSKIP("this build has no shader compiler");
    }

    for (const char* name : {"spectrum", "orb_glass_sim", "orb_glass", "orb_bubble_sim", "orb_bubble", "orb_metal_sim", "orb_metal", "orb_threads_sim", "orb_threads", "galaxy", "retro_tv", "stage_sim", "cover_lens", "silk", "block_heart", "spiral_sim", "spiral", "sound_sea_sim", "sound_sea"}) {
        const QByteArray code = builtin(name);
        QVERIFY2(!code.isEmpty(), name);

        QElapsedTimer took;
        took.start();
        const shadertoy::Baked baked =
            shadertoy::baked(shadertoy::wrapped(code), shadertoy::Device::Direct3D);
        const qint64 ms = took.elapsed();

        QVERIFY2(baked.shader.isValid(), qPrintable(baked.error));
        QVERIFY2(baked.shader.availableShaders().contains(
                     QShaderKey(QShader::HlslShader, QShaderVersion(50))),
                 name);
        // Baking one takes a fifth of a second and more; looking one up,
        // nothing like it.
        QVERIFY2(ms < 40, qPrintable(QStringLiteral("%1 took %2 ms").arg(QString::fromUtf8(name)).arg(ms)));
    }
}

QTEST_GUILESS_MAIN(TestShadertoySource)
#include "tst_shadertoy_source.moc"
