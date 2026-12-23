#include "view/renderer_support.h"

#include <QFile>
#include <QObject>
#include <QSGRendererInterface>
#include <QString>
#include <QStringList>
#include <QTest>

using lw::view::rendererRunsOurShaders;

// Which way the scene draws itself, and whether there is anything to draw it
// with.
//
// The choice is tested here rather than on screen because it has to be right
// on machines this suite will never run on: the one answer that matters is
// the one given to a renderer that cannot run a shader at all, and a test
// that needed such a renderer to try it could only ever be run on one.
class TestRendererSupport : public QObject {
    Q_OBJECT

private slots:
    void drawsThePlainerWayWhereNothingCanRunAShader();
    void drawsWithShadersWhereSomethingCan();
    void saysNothingForAnItemThatIsInNoWindow();
    void bakesEveryShaderTheSceneAsksFor_data();
    void bakesEveryShaderTheSceneAsksFor();
    void agreesWithWhatTheBuildHas();
};

void TestRendererSupport::drawsThePlainerWayWhereNothingCanRunAShader() {
    // The software renderer draws with a painter and has no pipeline to put
    // a shader in. It is what a machine with no usable graphics device falls
    // back to, and what this suite draws with.
    QVERIFY(!rendererRunsOurShaders(QSGRendererInterface::Software));

    // A renderer that has not said what it is, or one that draws nothing at
    // all, is not somewhere to send a shader either.
    QVERIFY(!rendererRunsOurShaders(QSGRendererInterface::Unknown));
    QVERIFY(!rendererRunsOurShaders(QSGRendererInterface::Null));
    QVERIFY(!rendererRunsOurShaders(QSGRendererInterface::OpenVG));
}

void TestRendererSupport::drawsWithShadersWhereSomethingCan() {
    const QList<QSGRendererInterface::GraphicsApi> able = {
        QSGRendererInterface::OpenGL,
        QSGRendererInterface::Direct3D11,
        QSGRendererInterface::Direct3D12,
        QSGRendererInterface::Vulkan,
        QSGRendererInterface::Metal,
    };

    // Only where something was baked to run: a build without the tool draws
    // the plainer way everywhere, which is the same answer the software
    // renderer gets.
    for (const QSGRendererInterface::GraphicsApi api : able) {
        QCOMPARE(rendererRunsOurShaders(api), lw::view::Renderer::allowed());
    }
}

void TestRendererSupport::saysNothingForAnItemThatIsInNoWindow() {
    // Nothing to ask, so the answer is the one that always draws something:
    // a frame of the plainer picture costs a frame of the plainer picture,
    // where guessing the other way costs a frame of nothing at all.
    QVERIFY(!rendererRunsOurShaders(nullptr));
}

void TestRendererSupport::bakesEveryShaderTheSceneAsksFor_data() {
    QTest::addColumn<QString>("shader");

    for (const QString& name : QStringList{QStringLiteral("bar.vert"),
                                           QStringLiteral("bar.frag"),
                                           QStringLiteral("glass_bar.vert"),
                                           QStringLiteral("glass_bar.frag"),
                                           QStringLiteral("sheen.frag"),
                                           QStringLiteral("shadow.frag")}) {
        QTest::newRow(qPrintable(name)) << name;
    }
}

void TestRendererSupport::bakesEveryShaderTheSceneAsksFor() {
    QFETCH(QString, shader);

    if (!lw::view::Renderer::allowed()) {
        QSKIP("this build has no shaders of its own");
    }

    // Every shader the scene names is in the binary. A name that is right in
    // the source and wrong in the resources draws nothing at all, which on a
    // dark desktop looks exactly like a scene that is working.
    const QString where = QStringLiteral(":/lw/view/%1.qsb").arg(shader);
    QVERIFY2(QFile::exists(where), qPrintable(where));

    QFile baked(where);
    QVERIFY(baked.open(QIODevice::ReadOnly));
    QVERIFY2(baked.size() > 0, qPrintable(where));
}

void TestRendererSupport::agreesWithWhatTheBuildHas() {
#ifdef LW_HAS_SHADERS
    // Built with the tool, and nobody asked for the plainer way, so the two
    // halves of the question agree.
    QCOMPARE(lw::view::Renderer::allowed(), !qEnvironmentVariableIsSet("LW_NO_SHADERS"));
#else
    QVERIFY(!lw::view::Renderer::allowed());
#endif
}

QTEST_MAIN(TestRendererSupport)
#include "tst_renderer_support.moc"
