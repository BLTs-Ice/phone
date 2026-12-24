#include "earscreen.h"

#include "proximity.h"

EarScreen::EarScreen(const Proximity *proximity, Tell tell, QObject *parent) : QObject(parent) {
    m_again.setInterval(1000);
    connect(&m_again, &QTimer::timeout, this, [tell] { tell(QStringLiteral("near")); });
    connect(proximity, &Proximity::coveredChanged, this, [this, proximity, tell] {
        if (proximity->covered())
            m_again.start();
        else
            m_again.stop();
        tell(proximity->covered() ? QStringLiteral("near") : QStringLiteral("far"));
    });
}
