# Jak čeština vznikla a co se ověřilo

## Podklady a překlad

1. Z místní kopie hry 1.0.2.1 se pomocí [ViceRPF](https://github.com/0x000NULL/vicerpf) načetly jazykové tabulky základní hry i příběhového balíku. Anglické znění se spojilo s odpovídajícími jazykovými verzemi podle tabulky, ID textu a varianty.
2. Dialogy a rozhraní se zpracovaly odděleně. Značky časování, formátování, ikony, názvy tlačítek, číselné zástupné symboly a zalomení se oddělily od překladu.
3. První české návrhy vytvořil místní anglicko-český model OPUS-MT z balíčku Argos Translate. U vybraných dlouhých a podezřelých vět se porovnal druhý návrh z HY-MT1.5-1.8B přes llama.cpp. Vstupy se překládaly po větách i ve větších celcích. Rozhodovala mimo jiné úplnost, zachování jmen, délka a shoda značek.
4. Menší překladoví agenti zpracovali samostatné sady nastavení, tlačítek, úkolů, SMS, hlášek misí a popisů zvuků. Následovaly cílené korektury. Část případů má víc českých významů podle ID. „Feed“ v telefonu označuje příspěvky a u zvířat znamená „Nakrmit“.
5. Poslední korektura změnila 409 položek rozhraní a zpráv oproti verzi na snímcích. Z toho bylo 340 úprav podle rodu. Zbytek zahrnuje SMS, stavové texty a krátké akce. Titulky dostaly i opravy dvou podob výrazu „Hold the fuck up“.

Jde o rychlý komunitní překlad s pomocí AI. Všechny výsledky prošly technickými kontrolami, jazyková korektura byla výběrová. Snímky telefonu, nastavení, akcí a titulků v README ukazují skutečné hraní před posledními opravami.

## Jak se rozlišuje rod

Při překladu dialogu se připraví výchozí podoba a případně varianty pro ženu a muže. Pokud hra předá podporované ID mluvčího, mod vybere odpovídající podobu. Ve zveřejněném slovníku je 527 ID s přiřazeným rodem. U neznámého ID zůstane výchozí varianta. U zpráv se opravuje příslušný text přímo podle ID a kontextu.

V polské verzi lze hledat zejména tvary minulého času v první osobě. Například „chciałam“ ukazuje na ženu. Hledání odlišných tvarů v českém textu vytipovalo 350 možných neshod u rozhraní a zpráv. Každý návrh vyžaduje kontrolu, protože podobnou koncovku může mít jiné slovo nebo replika v citaci.

U zprávy od Andy pomohlo srovnání stejného ID v různých jazycích. Polské „chcialam“ a ruské „хотела“ potvrzují ženský rod pisatelky. Japonské vyjadřování jej podporuje jen nepřímo. Čínské „她“ v navazující zprávě odkazuje na Luciu. Proto samo o sobě neurčuje, kdo píše. Japonština, zjednodušená i tradiční čínština se prověřovaly výběrově. Porovnání všech vět ve všech jazycích neproběhlo.

| Před korekturou | Vydaná verze |
| --- | --- |
| „Chtěl jsem jen říct…“ | „Jen jsem ti chtěla říct…“ |
| „Nebudu to pokazit. A vzpomenu si na to. Díky.“ | „Nepokazím to. A nezapomenu. Díky.“ |
| „Klonový klíč“ | „Zkopírovat klíč“ |

## Kontroly před vydáním

- U 486 445 z 489 416 vybraných záznamů dialogů existuje přesná shoda v původním pracovním slovníku. Z toho u časovaných replik vychází 22 466 z 22 523. Více záznamů může používat stejnou větu.
- Veřejný slovník titulků má 466 353 jedinečných klíčů včetně použitých úseků vět. Rozhraní má 62 870 záznamů pro 53 914 různých anglických znění. Čísla nelze jednoduše sečíst.
- U každého záznamu rozhraní proběhlo porovnání s místními daty, kontrola ID, UTF-8, značek, zástupných symbolů a číslic. Dvě zkontrolované zprávy používají číslice jako slova, například „b4“ a „2gether“. V češtině se význam vypisuje slovně.
- Kontrola vydaných slovníků ověřila, že se při změně klíčů na SHA-256 neztratil žádný záznam. Následovalo opětovné načtení obou souborů a porovnání obsahu. Editor byl otestován na změně jedné SMS, variantách rodů, chybných značkách, číslech, poškozených datech i ochraně před přepsáním.
- Nativní testy kontrolují čtyři místa předání dialogu a dvě cesty rozhraní na místních testovacích funkcích. Obraz hry při nich slouží jen ke čtení a kontrole verze. Testy prověřují také návrat původní věty při neshodě, odmítnutí poškozeného slovníku a konfliktu.
- Současné načtení obou částí bylo ověřeno ve hře při vývoji. Při různých rozlišeních se delší texty mohou zalomit nebo nevejít. Každou misi, větev příběhu a konverzaci jsme ve hře neprošli.

## Co dělá DLL

[VODKA](https://github.com/skuza-oss/vodka) načte zvolené nativní mody. Ty před zapojením kontrolují podporovanou verzi v paměti. Při návrhu se porovnávaly i veřejné poznatky z [arabské lokalizace](https://github.com/Tetn5/GTA6-Arabic). Mod překládá až text určený k zobrazení a do archivu hry nic nezapisuje.

Veřejná verze vyhledává SHA-256 přesného anglického znění v UTF-8. Rozhraní navíc vyžaduje ID. Otisky vznikají místně přes Windows CNG. Veřejné soubory neobsahují databázi původního anglického scénáře, další jazykové archivy, modely ani instalaci hry. Některé názvy a části vět v českém překladu zůstávají anglicky.

## Sestavení DLL ze zdrojů

Na Windows x64 se při přípravě použil Zig 0.13.0. Z kořene repozitáře spusť

```powershell
.\build.ps1 -Zig zig
```

Dvojice DLL vznikne ve složce `dist`. Pro kontrolu celé sady do této složky přidej z odpovídajícího vydání oba soubory `.csb`. K testu editoru stačí Python 3.10 nebo novější. Volitelný nativní test vyžaduje místní soubor obrazu podporované verze Vodky.

```powershell
py -3 tools/test_editor.py -v
.\build.ps1 -Zig zig -Image "CESTA_K_MISTNIMU_OBRAZU_VODKY.dll"
```

Skript sestavuje DLL a testy. Pro běžnou úpravu češtiny použij [editor hotových slovníků](KOREKTURY.md). Původní herní data ani pracovní databáze modelů nejsou k opravám potřeba.
