#ifdef PHONE_HAS_NUMBERING_PLANS
#include <phonenumbers/phonenumberutil.h>
#include <phonenumbers/shortnumberinfo.h>
#endif

#include "dialplan.h"
#include "phonenumber.h"

void DialPlan::setCapabilities(const QJsonObject &caps) {
    // A legacy provider may already handle national numbers.
    const QJsonValue handlesNational = caps["national_dialing"];
    m_assist = handlesNational.isBool() && !handlesNational.toBool();
}

void DialPlan::simEvent(const QJsonObject &event) {
    // A ready card can replace another ready card between two updates.
    m_home.clear();
    const QString kind = event["kind"].toString();
    if ((kind != "snapshot" && kind != "state") || event["state"].toString() != "ready")
        return;
    const QString home = event["home_country"].toString();
    if (home.size() != 2)
        return;
    for (const QChar ch : home)
        if (!(ch >= 'A' && ch <= 'Z') && !(ch >= 'a' && ch <= 'z'))
            return;
    m_home = home.toUpper();
}

QString DialPlan::destination(const QString &input) const {
    const QString digits = PhoneNumber::dialString(input);
#ifdef PHONE_HAS_NUMBERING_PLANS
    if (!m_assist || m_home.isEmpty() || digits.isEmpty() || digits.size() > 40 ||
        digits.startsWith("00") || digits.startsWith('+') || digits.contains('*') || digits.contains('#'))
        return digits;

    namespace pn = i18n::phonenumbers;
    const auto *util = pn::PhoneNumberUtil::GetInstance();
    const auto home = m_home.toStdString();
    const auto number = digits.toStdString();
    const int code = util->GetCountryCodeForRegion(home);
    pn::PhoneNumber parsed;
    if (code <= 0 || util->ParseAndKeepRawInput(number, home, &parsed) != pn::PhoneNumberUtil::NO_PARSING_ERROR ||
        parsed.country_code_source() == pn::PhoneNumber::FROM_NUMBER_WITH_IDD || parsed.country_code() != code ||
        !util->IsValidNumber(parsed))
        return digits;
    static const pn::ShortNumberInfo shortNumbers;
    if (shortNumbers.IsEmergencyNumber(number, home) || shortNumbers.IsValidShortNumberForRegion(parsed, home))
        return digits;

    std::string full;
    util->Format(parsed, pn::PhoneNumberUtil::E164, &full);
    if (!full.empty() && full.size() <= 16 && full.front() == '+')
        return QString::fromStdString(full);
#endif
    return digits;
}
