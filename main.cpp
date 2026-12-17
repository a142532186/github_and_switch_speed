#include "dialog.h"
#include <QApplication>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("SpeedQt");
    a.setOrganizationName("GitHubSpeedQt");

    Dialog w;
    w.show();

    const QStringList args = a.arguments();
    int idx = args.indexOf("--selftest");
    if (idx >= 0) {
        int secs = 20;
        if (idx + 1 < args.size()) {
            bool ok = false;
            int v = args.at(idx + 1).toInt(&ok);
            if (ok && v > 0)
                secs = v;
        }
        w.autoStartForTest(secs);
    }

    return a.exec();
}