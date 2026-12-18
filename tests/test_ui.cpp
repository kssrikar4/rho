#include "ui/MainWindow.h"
#include "ui/PeriodicTableDialog.h"

#include <QtTest>

class TestUi : public QObject {
    Q_OBJECT

private slots:
    void testMainWindowInstantiation() {
        rho::ui::MainWindow win;
        QVERIFY(win.viewport() != nullptr);
        QCOMPARE(win.molecule().atoms().size(), size_t{3}); // Water loaded initially
        QCOMPARE(win.molecule().bonds().size(), size_t{2});
    }

    void testPeriodicTableDialog() {
        rho::ui::PeriodicTableDialog dlg(7);
        QCOMPARE(dlg.selectedAtomicNumber(), 7);
    }
};

QTEST_MAIN(TestUi)
#include "test_ui.moc"
