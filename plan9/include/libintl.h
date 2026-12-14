// No translations on Plan 9: gettext gives back its argument.
#pragma once

inline char* gettext(const char* s) { return const_cast<char*>(s); }
inline char* ngettext(const char* s, const char* p, unsigned long n) { return const_cast<char*>(n == 1 ? s : p); }
inline char* textdomain(const char* d) { return const_cast<char*>(d); }
inline char* bindtextdomain(const char*, const char* dir) { return const_cast<char*>(dir); }
inline char* bind_textdomain_codeset(const char*, const char* c) { return const_cast<char*>(c); }
