#include "check.hpp"
#include "core/i18n.hpp"

TEST(wiiu_language_codes_map_to_supported_languages) {
    CHECK(langFromWiiU(1) == Lang::En);
    CHECK(langFromWiiU(2) == Lang::Fr);
    CHECK(langFromWiiU(3) == Lang::De);
    CHECK(langFromWiiU(4) == Lang::It);
    CHECK(langFromWiiU(5) == Lang::Es);
    CHECK(langFromWiiU(8) == Lang::Nl);
    CHECK(langFromWiiU(9) == Lang::Pt);
    CHECK(langFromWiiU(10) == Lang::Ru);
}
TEST(languages_without_font_glyphs_fall_back_to_english) {
    CHECK(langFromWiiU(0) == Lang::En);   // Japanese
    CHECK(langFromWiiU(6) == Lang::En);   // Chinese (simplified)
    CHECK(langFromWiiU(7) == Lang::En);   // Korean
    CHECK(langFromWiiU(11) == Lang::En);  // Chinese (traditional)
    CHECK(langFromWiiU(999) == Lang::En);
}
TEST(text_table_is_complete_and_in_order) {
    CHECK(i18nTableOk());
    for (int l = 0; l < kLangCount; ++l) {
        setLang((Lang)l);
        for (int s = 0; s < kStrCount; ++s) CHECK(tr((Str)s)[0] != '\0');
    }
    setLang(Lang::En);
}
TEST(english_is_the_default) {
    CHECK(lang() == Lang::En);
    CHECK_STR(tr(S_TabButtons), "Buttons");
}
TEST(switching_language_changes_text) {
    setLang(Lang::Pt);
    CHECK_STR(tr(S_TabButtons), "Botões");
    setLang(Lang::De);
    CHECK_STR(tr(S_TabButtons), "Tasten");
    setLang(Lang::En);
}

TEST(missing_cyrillic_capitals_fall_back_to_lookalikes) {
    CHECK(lookalikeGlyph(0x041E) == 'O');     // Cyrillic O -> Latin O
    CHECK(lookalikeGlyph(0x041F) == 0x043F);  // Cyrillic Pe -> lowercase pe
    CHECK(lookalikeGlyph('A') == 'A');        // everything else stays
}
