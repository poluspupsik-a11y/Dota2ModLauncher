// i18n.hpp - the three languages the window speaks, and the one lookup that
// turns an English source string into the current one.
#pragma once

#include <string>

enum class Lang
{
    En,
    Ru,
    Zh
};

Lang Language();
void SetLanguage(Lang language);
Lang LanguageFromCode(const std::string& code);
const char* LanguageCode(Lang language);
const char* LanguageName(Lang language);

// Returns the translation of an English source string, or the source itself when
// the table has no row for it: a missing line shows English, never an empty label.
const char* Tr(const char* english);
