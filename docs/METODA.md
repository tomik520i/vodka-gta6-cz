# Jak čeština vznikla a co se ověřilo

## Podklady a překlad

1. Z místní kopie hry 1.0.2.1 se pomocí [ViceRPF](https://github.com/0x000NULL/vicerpf) načetly jazykové tabulky základní hry, příběhového balíku i miniher. Anglické znění se spojilo s odpovídajícími jazykovými verzemi podle tabulky, ID textu a varianty.
2. Dialogy a rozhraní se zpracovaly odděleně. Značky časování, formátování, ikony, názvy tlačítek, číselné zástupné symboly a zalomení se oddělily od překladu.
3. První české návrhy vytvořil místní anglicko-český model OPUS-MT z balíčku Argos Translate. U vybraných dlouhých a podezřelých vět se porovnal druhý návrh z HY-MT1.5-1.8B přes llama.cpp. Vstupy se překládaly po větách i ve větších celcích. Rozhodovala mimo jiné úplnost, zachování jmen, délka a shoda značek.
4. Menší překladoví agenti zpracovali samostatné sady nastavení, tlačítek, úkolů, SMS, hlášek misí a popisů zvuků. Následovaly cílené korektury. Část případů má víc českých významů podle ID. „Feed“ v telefonu označuje příspěvky a u zvířat znamená „Nakrmit“.
5. Ve druhé betě pracovali na konkrétních textech tři překladoví podagenti GPT-6.2 Sol. Prošli všech 2 297 řádků se značkou `~n~~m~` pro změnu mluvčího, celou tabulku vyzvednutí Lucie (2 995 položek včetně prázdných) a dalších 75 dlouhých bloků se 6 696 replikami. Tyto skupiny se mohou překrývat. Využívali angličtinu, předchozí češtinu a podle potřeby srovnání s polštinou a ruštinou. Další kontrola se zaměřila na návaznost vět, záměny významů a názvy. Například souostroví Keys se v některých větách překládalo jako klíče.
6. Opravy pro určitou situaci se přiřadily k ID a otisku originálu. Krátká věta vytržená z rozhovoru může v jiné situaci potřebovat jiný rod. Sdílený překlad podle textu se proto používá s ohledem na případné rozdíly.

## Jak spolu souvisí jednotlivé řádky

Hra ukládá lokalizační tabulky podle otisků. Pořadí v souboru neodpovídá rozhovoru. U části ID se dá podle posledních znaků číslovaných klíčů JOAAT dohledat společný základ a pokračování číselné řady. Vyhledávání zůstalo vždy uvnitř jedné tabulky. Při přechodu z 9 na 10 a z 99 na 100 se ověřovala návaznost další číslice. Značky časování a změny mluvčích uvnitř textu zůstaly zachované.

Z 491 112 možných titulků se tímto způsobem podařilo zařadit 221 925 do skupin s dalšími položkami. Do indexu [sceny.tsv](../tools/sceny.tsv) se dostalo 219 415 jednoznačných ID z dostupného slovníku v 72 264 skupinách. V každém řádku indexu jsou ID jednoho bloku v odhadovaném pořadí. Někdy patří sousední položky k alternativním odpovědím nebo ke střihu mezi scénami. Skutečné pořadí při hraní závisí na volbě hráče. Index slouží ke korektuře a do hry se nekopíruje.

## Jak se rozlišuje rod

Při překladu dialogu se připraví výchozí podoba a případně varianty pro ženu a muže. Pokud hra předá podporované ID mluvčího, mod vybere odpovídající podobu. Ve zveřejněném slovníku je 943 ID s přiřazeným rodem. U neznámého ID zůstane výchozí varianta. U zpráv se opravuje příslušný text přímo podle ID a kontextu.

V polské verzi lze hledat zejména tvary minulého času v první osobě. Například „chciałam“ ukazuje na ženu. Hledání odlišných tvarů v českém textu vytipovalo 350 možných neshod u rozhraní a zpráv. Každý návrh vyžaduje kontrolu, protože podobnou koncovku může mít jiné slovo nebo replika v citaci.

U zprávy od Andy pomohlo srovnání stejného ID v různých jazycích. Polské „chcialam“ a ruské „хотела“ potvrzují ženský rod pisatelky. Japonské vyjadřování jej podporuje jen nepřímo. Čínské „她“ v navazující zprávě odkazuje na Luciu. Proto samo o sobě neurčuje, kdo píše. Japonština, zjednodušená i tradiční čínština se prověřovaly výběrově. Porovnání všech vět ve všech jazycích neproběhlo.

| Před korekturou | Vydaná verze |
| --- | --- |
| „Chtěl jsem jen říct…“ | „Jen jsem ti chtěla říct…“ |
| „Nebudu to pokazit. A vzpomenu si na to. Díky.“ | „Nepokazím to. A nezapomenu. Díky.“ |
| „Klonový klíč“ | „Zkopírovat klíč“ |

## Kontroly druhé bety

- Základní hra, příběh a minihry daly dohromady 579 495 řádků ve 2 347 tabulkách. Z nich bylo 4 421 prázdných. U 559 991 řádků se našla shoda alespoň jednou cestou. Z toho se u 559 770 výchozí text skutečně liší od předlohy. Některé opravy obnovují původní jména nebo označení modelů. Zbylé položky zahrnují čísla, symboly, jména, značky a také dosud nevyřešené texty.
- Z 491 112 kandidátů na dialog našlo přímou shodu podle textu 490 185. Výběr používá i interpunkci a časování, takže může zahrnovat třeba příspěvek z telefonu. Slovník má navíc pomocné klíče pro úryvky a varianty interpunkce. Jejich počet nevypovídá o počtu přeložených scén.
- Kontrola porovnávala na všech řádcích ID, otisk původního textu a dostupné české znění. Hlídané jsou zejména neprázdnost, kódování a pořadí značek. Pro hledání možných chyb v rodě se porovnávaly dostupné tvary v polštině, ruštině, italštině a španělštině. Někdy lze určit rod mluvčího, jindy oslovované osoby. Repliky s více mluvčími vyžadují zvláštní pozornost.
- Nativní test nad 579 495 původními řádky ověřil vrácené texty, včetně původního znění při nenalezené shodě. U 490 185 přímých shod se ověřily výchozí, ženská a mužská varianta. Test dále kontroloval čtyři cesty titulků a dvě cesty rozhraní, odlišnou interpunkci, poškozený slovník a nesprávné ID. Obraz podporované verze sloužil testům jako vstupní data.
- Pět testů editoru kontrolovalo zpětné načtení všech tří slovníků, úpravu SMS, rodové varianty, odmítnutí poškozených dat a výpis série podle ID. ZIP po sestavení prošel kontrolou CRC a porovnáním otisků souborů.
- Samostatně se při vývoji předchozí verze zkoušelo zobrazení ve hře. Snímky v README zachycují dřívější sestavení. Testy nad soubory nepotvrzují, že hra každou repliku pošle správnou cestou. Celá hra neprošla jazykovou korekturou větu po větě ani odehráním všech větví.

## Co dělá DLL

[VODKA](https://github.com/skuza-oss/vodka) načte zvolené nativní mody. Ty před zapojením kontrolují podporovanou verzi v paměti. Při návrhu se porovnávaly i veřejné poznatky z [arabské lokalizace](https://github.com/Tetn5/GTA6-Arabic). Mod překládá až text určený k zobrazení a do archivu hry nic nezapisuje.

Veřejná verze vyhledává SHA-256 přesného anglického znění v UTF-8. Rozhraní a `DialogyCZ.csb` vyžadují navíc ID. Pokud jsou oba moduly načtené, může se nejprve přeložit celý řádek včetně časování. Modul titulků umí u jednoznačných českých znění později doplnit variantu podle mluvčího. Při neshodě zkouší také sjednocení mezer a typografických uvozovek. Otisky vznikají místně přes Windows CNG. Veřejné soubory neobsahují databázi původního anglického scénáře, další jazykové archivy, modely ani instalaci hry. Některé názvy a části vět v českém překladu zůstávají anglicky.

## Sestavení DLL ze zdrojů

Na Windows x64 se při přípravě použil Zig 0.13.0. Z kořene repozitáře spusť

```powershell
.\build.ps1 -Zig zig
```

Dvojice DLL vznikne ve složce `dist`. Pro kontrolu celé sady do této složky přidej z odpovídajícího vydání všechny tři soubory `.csb`. K testu editoru stačí Python 3.10 nebo novější. Volitelný nativní test vyžaduje místní soubor obrazu podporované verze Vodky.

```powershell
py -3 tools/test_editor.py -v
.\build.ps1 -Zig zig -Image "CESTA_K_MISTNIMU_OBRAZU_VODKY.dll"
```

Skript sestavuje DLL a testy. Pro běžnou úpravu češtiny použij [editor hotových slovníků](KOREKTURY.md). Původní herní data ani pracovní databáze modelů nejsou k opravám potřeba.
