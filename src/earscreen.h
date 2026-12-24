#pragma once

#include <QObject>
#include <QTimer>
#include <functional>

class Proximity;

// Asks the system to turn the screen and its touch off while the phone is at
// the ear. The system forgets a request after a few seconds, so that an app
// that crashed leaves no dark screen; it is repeated for as long as it holds.
// A system that doesn't know the request leaves the screen to the black cover
// in the window.
class EarScreen : public QObject {
    Q_OBJECT

public:
    using Tell = std::function<void(const QString &request)>;
    EarScreen(const Proximity *proximity, Tell tell, QObject *parent = nullptr);

private:
    QTimer m_again;
};
