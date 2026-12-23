#ifndef TIMEZONES_H
#define TIMEZONES_H

struct TimezoneOption {
    const char* group;
    const char* label;
    const char* value; // POSIX TZ string for newlib setenv("TZ", ...)
};

// Curated human-friendly list of common time zones. Values come from the IANA
// tz database converted to POSIX TZ strings (nayarsystems/posix_tz_db).
static constexpr TimezoneOption kTimezoneOptions[] = {
    {"Canada & US", "Eastern (Montreal, Toronto, New York)", "EST5EDT,M3.2.0,M11.1.0"},
    {"Canada & US", "Central (Winnipeg, Chicago)", "CST6CDT,M3.2.0,M11.1.0"},
    {"Canada & US", "Mountain (Edmonton, Denver)", "MST7MDT,M3.2.0,M11.1.0"},
    {"Canada & US", "Pacific (Vancouver, Los Angeles)", "PST8PDT,M3.2.0,M11.1.0"},
    {"Canada & US", "Atlantic (Halifax)", "AST4ADT,M3.2.0,M11.1.0"},
    {"Canada & US", "Newfoundland (St. John's)", "NST3:30NDT,M3.2.0,M11.1.0"},
    {"Canada & US", "Saskatchewan / Mexico City (no DST)", "CST6"},
    {"Canada & US", "Yukon / Arizona (no DST)", "MST7"},
    {"Canada & US", "Alaska (Anchorage)", "AKST9AKDT,M3.2.0,M11.1.0"},
    {"Canada & US", "Hawaii (Honolulu)", "HST10"},

    {"Latin America", "Bogota / Lima", "<-05>5"},
    {"Latin America", "Sao Paulo / Buenos Aires / Montevideo", "<-03>3"},
    {"Latin America", "Santiago", "<-04>4<-03>,M9.1.6/24,M4.1.6/24"},

    {"Europe", "London / Dublin", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe", "Lisbon", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Europe", "Paris / Berlin / Madrid / Rome / Amsterdam", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe", "Athens / Helsinki / Bucharest / Kyiv", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe", "Istanbul", "<+03>-3"},
    {"Europe", "Moscow", "MSK-3"},

    {"Asia & Middle East", "Jerusalem", "IST-2IDT,M3.4.4/26,M10.5.0"},
    {"Asia & Middle East", "Dubai / Riyadh", "<+04>-4"},
    {"Asia & Middle East", "Karachi", "PKT-5"},
    {"Asia & Middle East", "Mumbai / Delhi", "IST-5:30"},
    {"Asia & Middle East", "Dhaka", "<+06>-6"},
    {"Asia & Middle East", "Bangkok", "<+07>-7"},
    {"Asia & Middle East", "Jakarta", "WIB-7"},
    {"Asia & Middle East", "Singapore / Hong Kong / Beijing / Taipei", "<+08>-8"},
    {"Asia & Middle East", "Seoul", "KST-9"},
    {"Asia & Middle East", "Tokyo", "JST-9"},

    {"Africa", "Cairo", "EET-2EEST,M4.5.5/0,M10.5.4/24"},
    {"Africa", "Johannesburg", "SAST-2"},
    {"Africa", "Lagos", "WAT-1"},
    {"Africa", "Nairobi", "EAT-3"},

    {"Oceania", "Sydney / Melbourne", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Oceania", "Brisbane", "AEST-10"},
    {"Oceania", "Adelaide", "ACST-9:30ACDT,M10.1.0,M4.1.0/3"},
    {"Oceania", "Darwin", "ACST-9:30"},
    {"Oceania", "Perth", "AWST-8"},
    {"Oceania", "Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3"},

    {"UTC", "UTC", "UTC0"},
};

#endif // TIMEZONES_H
