#include "proximity.h"

#include <QDir>

namespace {

// Quick enough that the screen is off before the ear touches it.
constexpr int PollMs = 100;

int numberIn(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().trimmed().toInt() : 0;
}

} // namespace

Proximity::Proximity(const QString &devices, QObject *parent) : QObject(parent) {
    const QDir root(devices);
    for (const QString &name : root.entryList({"iio:device*"}, QDir::Dirs | QDir::NoDotAndDotDot)) {
        // One without a level can't say what near is.
        const int level = numberIn(root.filePath(name + "/in_proximity_nearlevel"));
        const QString value = root.filePath(name + "/in_proximity_raw");
        if (level > 0 && QFile::exists(value)) {
            m_value.setFileName(value);
            m_level = level;
            break;
        }
    }
    m_poll.setInterval(PollMs);
    connect(&m_poll, &QTimer::timeout, this, &Proximity::read);
}

void Proximity::setWatching(bool on) {
    on = on && available();
    if (on == watching())
        return;
    if (on) {
        m_poll.start();
        read();
    } else {
        m_poll.stop();
        setCovered(false);
    }
    emit watchingChanged();
}

// Each reading of a sysfs attribute needs the file opened again or rewound;
// a sensor that can't be read (the phone is waking) says nothing new.
void Proximity::read() {
    if (!m_value.open(QIODevice::ReadOnly | QIODevice::Unbuffered))
        return;
    bool ok = false;
    const int value = m_value.readAll().trimmed().toInt(&ok);
    m_value.close();
    if (ok)
        setCovered(value >= m_level);
}

void Proximity::setCovered(bool on) {
    if (on == m_covered)
        return;
    m_covered = on;
    emit coveredChanged();
}
