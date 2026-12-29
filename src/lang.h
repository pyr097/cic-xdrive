/* The languages of the module. The user's choice wins; on Auto it follows the CIC, and uses English when
 * the CIC is in any other language. Texts are UTF-8: the BMW list shows the accents. The renderer spells
 * them out up to Italian, and has all the letters of the languages after it. All of this is read and written with the lock of the module held. */
enum { LANG_AUTO, LANG_EN, LANG_ES, LANG_DE, LANG_FR, LANG_IT, LANG_NL, LANG_PT, LANG_PL, LANG_RU, LANGS }; /* same order as Live Monitor */
static unsigned cic_lang,lang_choice; /* coding value of BMW, 0 = not known yet; LANG_* */
static const char *const lang_names[LANGS]={"Auto","English","Espa\xc3\xb1ol","Deutsch","Fran\xc3\xa7" "ais","Italiano","Nederlands","Português","Polski","Русский"};
#define CIC_RUSSIAN 17u
static int bmw_list; /* the texts are for the BMW list, drawn by the CIC with its own font */

static unsigned lang_wanted(void)
{
    if(lang_choice>LANG_AUTO && lang_choice<LANGS) return lang_choice;
    switch(cic_lang) {
    case 1: return LANG_DE;
    case 4: case 16: return LANG_ES;
    case 5: return LANG_IT;
    case 6: case 15: return LANG_FR;
    case 7: case 8: return LANG_NL; /* Flemish, Dutch */
    case 14: return LANG_PT;
    case CIC_RUSSIAN: return LANG_RU;
    case 18: return LANG_PL;
    default: return LANG_EN;
    }
}
/* Only a CIC that is itself in Russian is sure to have the letters in its own font. */
static unsigned lang_now(void)
{
    unsigned lang=lang_wanted();
    return bmw_list && lang==LANG_RU && cic_lang!=CIC_RUSSIAN?LANG_EN:lang;
}
/* The same for Polish, which can be read without its own letters. */
static void lang_plain(char *s)
{
    static const char letters[]="ąaćcęełlńnóośsźzżzĄAĆCĘEŁLŃNÓOŚSŹZŻZ"; /* two bytes and the plain one */
    char *o=s;
    unsigned i;
    while(*s) {
        for(i=0;i+3<sizeof letters && strncmp(s,letters+i,2);i+=3) {}
        if(i+3<sizeof letters) { *o++=letters[i+2]; s+=2; }
        else *o++=*s++;
    }
    *o=0;
}
static const char *pick(const char *en,const char *es,const char *de,const char *fr,const char *it,
                        const char *nl,const char *pt,const char *pl,const char *ru)
{
    switch(lang_now()) {
    case LANG_ES: return es;
    case LANG_DE: return de;
    case LANG_FR: return fr;
    case LANG_IT: return it;
    case LANG_NL: return nl;
    case LANG_PT: return pt;
    case LANG_PL: return pl;
    case LANG_RU: return ru;
    default: return en;
    }
}
#define T pick
