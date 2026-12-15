# GTA VI česky pro VODKU

**Neoficiální rychlopřeklad pro příběhový režim · veřejná beta 0.1.0-beta.2**

[**Stáhnout češtinu pro Windows x64**](https://github.com/tomik520i/vodka-gta6-cz/releases/download/v0.1.0-beta.2/GTA-VI-Cestina-VODKA-v0.1.0-beta.2.zip) · [Všechna vydání](https://github.com/tomik520i/vodka-gta6-cz/releases) · [Vlastní opravy](docs/KOREKTURY.md) · [Jak překlad vznikl](docs/METODA.md)

České titulky a herní menu, nastavení, tlačítka, cíle misí, telefon, SMS i část příspěvků na sociálních sítích. Při hraní funguje překlad offline. Nepotřebuješ Python, překladový model ani klíč k API.

Podporovaná sestava je **hra 1.0.2.1 a [VODKA 0.7.5](https://github.com/skuza-oss/vodka)** na Windows x64. Potřebuješ vlastní instalaci hry. Mod nemění herní archivy, nastavení kamery ani uložené pozice. Launcher zůstane ve svém jazyce.

![České nastavení a schéma ovládání](img/nastaveni.png)

## Instalace

1. Vypni hru a stáhni výše uvedený balíček z Releases. Odkaz **Code → Download ZIP** obsahuje pouze zdrojový projekt.
2. Rozbal stažený ZIP. Pokud už češtinu používáš, přesuň všechny soubory starší češtiny do zálohy mimo složku `mods`. Zkontroluj také případné vypnuté varianty DLL.
3. Zkopíruj obsah rozbalené složky `mods` přímo do složky `mods` vedle `vodka.exe`. Ve standardní instalaci je to `%LOCALAPPDATA%\VODKA\mods`. Vyhni se vnoření `mods\mods`.
4. V launcheru v **Mods** zapni **Native mods** a obě české DLL. V **Settings → Game & Launcher → Game Language** nastav **English**. České texty se vybírají podle anglické předlohy.
5. Spusť hru a v nastavení titulků zapni **Titulky** a případně **Jména mluvčích**.

| Chceš používat | Soubory, které patří k sobě |
| --- | --- |
| Dialogy | `TitulkyCZ.dll` a `TitulkyCZ.csb` |
| Menu, telefon, mise, popisky a jména mluvčích | `RozhraniCZ.dll` a `RozhraniCZ.csb` |
| Úplné repliky před rozdělením na titulky | `DialogyCZ.csb` a obě výše uvedené dvojice |

**Při aktualizaci vyměň všech pět souborů najednou.** Se samotnou dvojicí titulků funguje vyhledávání podle textu. Se všemi pěti soubory se mod pokusí přeložit i původní souvislou repliku podle ID, ještě než ji hra rozdělí. DLL obsahují nativní kód bez digitálního podpisu. Kontrolní součty najdeš u vydání, zdrojové soubory v [src](src).

## Co se změnilo v druhé betě

- Hráči v autě viděli střídavě české a anglické věty. Nová verze vyhledává také celé dialogy, jednotlivé části časovaných titulků a některé varianty interpunkce.
- Při korektuře se spolu četly otázky a odpovědi. Ve scéně s vyzvednutím Lucie věta o pěti letech nově zní „Seděla jsi pět let v base,“ a pokračuje „a myslíš, že tě teď nechám jít spát?“
- Přibylo 416 rozpoznávaných ID mluvčích, české texty miniher, zpráv, popisků a dalších položek rozhraní.
- [Editor umí vypsat související repliky](docs/KOREKTURY.md#sceny) podle jednoho ID. K běžnému hraní ho nepotřebuješ.

## Co prošlo testem

| Kontrola nad místními daty | Výsledek |
| --- | ---: |
| Projité řádky v základní hře, příběhu a minihrách | 579 495 |
| Výběr možných titulků s přesnou shodou v titulkovém slovníku | 490 185 z 491 112 |
| Kompletní repliky s vlastním ID a otiskem textu v `DialogyCZ.csb` | 488 537 |
| Položky slovníku rozhraní | 70 728 |
| Rozpoznávaná ID mluvčích | 943 |

**Shoda ve slovníku neříká, co se skutečně ukáže při hraní.** Jedna věta může projít více cestami. Údaje se překrývají a nedají se sčítat. Při testech nad daty prošel každý řádek, jazyková kontrola pomocí AI pokryla vybrané části. Původní strojový překlad je stále základem velké části hry. Některé věty mohou zůstat anglicky, mít chybný rod, význam nebo délku. Názvy skladeb, některá vlastní jména, značky a citoslovce zůstávají záměrně původní. Text vykreslený přímo v obrázku nebo videu mod nezmění.

## Ukázky přímo ze hry

Snímky pocházejí z testovací verze před závěrečnými opravami. Detaily níže obsahují drobný příběhový spoiler a vulgární repliku.

<table>
<tr><td width="50%"><img src="img/telefon.png" alt="Zprávy od Andy před korekturou"></td><td width="50%"><img src="img/akce.png" alt="Česká nabídka interakce u auta před korekturou"></td></tr>
<tr><td>Telefon a SMS. Zprávu od Andy v této betě opravujeme na „Jen jsem ti chtěla říct…“ a odpověď na „Nepokazím to. A nezapomenu. Díky.“</td><td>Interakce ve světě. Vydaná verze už místo „Klonový klíč“ používá „Zkopírovat klíč“.</td></tr>
</table>

<details>
<summary>Dialog s původním označením mluvčího</summary>

![Česká replika se jménem mluvčího ze starší verze](img/titulky.png)

Na snímku běžely pouze české titulky. Se zapnutým RozhraniCZ se u rozpoznaných označení postav zobrazuje „Neznámý“ nebo „Neznámá“.

</details>

## Když něco nefunguje

- Ověř **English**, verzi hry, povolené nativní mody a přítomnost správného souboru `.csb` vedle každé DLL. Nemíchej soubory z různých verzí. Po změně restartuj hru.
- V souborech `RozhraniCZ.log` a `TitulkyCZ.log` ve složce `mods` hledej „Aktivni“. V `RozhraniCZ.log` zkontroluj také řádek `DialogyCZ:` s počtem načtených replik. Při hlášce `pouze rozhrani` zkontroluj obě DLL a nový `DialogyCZ.csb`.
- U nepodporované verze nebo při konfliktu s jiným módem se překlad nemusí zapnout. Při chybějící shodě zůstane původní text. Nepouštěj současně další mod, který mění stejnou část hry.
- Pro vypnutí ukonči hru a přepni příslušnou DLL v **Mods**. Pro úplné odebrání přesuň všech pět souborů mimo `mods` a případně obnov původní jazyk.

[Chceš opravit konkrétní větu?](docs/KOREKTURY.md) V přiloženém editoru ji najdeš podle češtiny, ID nebo přesné anglické předlohy. [Chybu můžeš také nahlásit](https://github.com/tomik520i/vodka-gta6-cz/issues). Pomůže verze modu, snímek, název nabídky či mise, kdo mluví a ke komu. Před sdílením skryj osobní údaje. Nepřikládej celé herní soubory ani výpisy dialogů.

Nezávislý fanouškovský projekt bez spojení s Rockstar Games, Take-Two nebo autory VODKY.
