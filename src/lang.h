/* The languages of the module. The user's choice wins; on Auto it follows the CIC, and uses English when
 * the CIC is in any other language. Texts are UTF-8: the BMW list shows the accents, the renderer spells
 * them out. All of this is read and written with the lock of the module held. */
enum { LANG_AUTO, LANG_EN, LANG_ES, LANG_DE, LANG_FR, LANG_IT, LANGS }; /* same order as Live Monitor */
static unsigned cic_lang,lang_choice; /* coding value of BMW, 0 = not known yet; LANG_* */
static const char *const lang_names[LANGS]={"Auto","English","Espa\xc3\xb1ol","Deutsch","Fran\xc3\xa7" "ais","Italiano"};

static unsigned lang_now(void)
{
    if(lang_choice>LANG_AUTO && lang_choice<LANGS) return lang_choice;
    switch(cic_lang) {
    case 1: return LANG_DE;
    case 4: case 16: return LANG_ES;
    case 5: return LANG_IT;
    case 6: case 15: return LANG_FR;
    default: return LANG_EN;
    }
}
static const char *pick(const char *en,const char *es,const char *de,const char *fr,const char *it)
{
    switch(lang_now()) {
    case LANG_ES: return es;
    case LANG_DE: return de;
    case LANG_FR: return fr;
    case LANG_IT: return it;
    default: return en;
    }
}
#define T pick
