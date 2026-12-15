# GTA VI česky pro VODKU

**Neoficiální rychlopřeklad pro příběhový režim · veřejná beta 0.1.0-beta.1**

[**Stáhnout češtinu pro Windows x64**](https://github.com/tomik520i/vodka-gta6-cz/releases/download/v0.1.0-beta.1/GTA-VI-Cestina-VODKA-v0.1.0-beta.1.zip) · [Všechna vydání](https://github.com/tomik520i/vodka-gta6-cz/releases) · [Vlastní opravy](docs/KOREKTURY.md) · [Jak překlad vznikl](docs/METODA.md)

České titulky a herní menu, nastavení, tlačítka, cíle misí, telefon, SMS i část příspěvků na sociálních sítích. Při hraní funguje překlad offline. Nepotřebuješ Python, překladový model ani klíč k API.

Podporovaná sestava je **hra 1.0.2.1 a [VODKA 0.7.5](https://github.com/skuza-oss/vodka)** na Windows x64. Potřebuješ vlastní instalaci hry. Mod nemění herní archivy, nastavení kamery ani uložené pozice. Launcher zůstane ve svém jazyce.

![České nastavení a schéma ovládání](img/nastaveni.png)

## Instalace

1. Vypni hru a stáhni výše uvedený balíček z Releases. Odkaz **Code → Download ZIP** obsahuje pouze zdrojový projekt.
2. Rozbal stažený ZIP. Pokud už češtinu používáš, přesuň starší dvojice souborů do zálohy mimo složku `mods`. Zkontroluj také případné vypnuté varianty DLL.
3. Zkopíruj obsah rozbalené složky `mods` přímo do složky `mods` vedle `vodka.exe`. Ve standardní instalaci je to `%LOCALAPPDATA%\VODKA\mods`. Vyhni se vnoření `mods\mods`.
4. V launcheru v **Mods** zapni **Native mods** a vybrané DLL. V **Settings → Game & Launcher → Game Language** nastav **English**. České texty se vybírají podle anglické předlohy.
5. Spusť hru a v nastavení titulků zapni **Titulky** a případně **Jména mluvčích**.

| Chceš používat | Soubory, které patří k sobě |
| --- | --- |
| Dialogy | `TitulkyCZ.dll` a `TitulkyCZ.csb` |
| Menu, telefon, mise, popisky a jména mluvčích | `RozhraniCZ.dll` a `RozhraniCZ.csb` |

Obě části můžeš zapnout nezávisle. Pro úplnou češtinu této bety použij všechny čtyři soubory ze stejného vydání. DLL jsou nativní kód bez digitálního podpisu. Kontrolní součty najdeš u vydání a zdrojové soubory v [src](src).

## Kolik toho je česky

| Oblast | Kontrola dat |
| --- | --- |
| Dialogy | Přesná shoda u 486 445 z 489 416 vybraných záznamů, přibližně 99,4 % |
| Rozhraní a další texty | 62 870 záznamů s českou náhradou |
| Nastavení | 806 z 823 položek přeloženo. Zbývají ikony, procenta, HUD, HDR a názvy hry a studia |
| Zvýrazněné cíle misí | 1 759 různých zadání a pokrytí všech 2 052 nalezených výskytů |
| Pokyny s ikonami tlačítek | 857 přeložených textů a 7 čistě ikonových řádků |

**Hodnota 99,4 % se vztahuje jen k výběru dialogů.** Části se překrývají a z čísel nelze vyvodit procento celé hry ani jazykovou správnost. Jde o strojový překlad s výběrovou korekturou. Chyby čekej hlavně u rodu, slangu, krátkých vět bez kontextu, vedlejších příspěvků, článků a názvů předmětů. Jména a některé značky zůstávají původní. Obrázky a texty ve videích mod nepřekládá.

## Ukázky přímo ze hry

Snímky pocházejí z testovací verze před závěrečnými opravami. Detaily níže obsahují drobný příběhový spoiler a vulgární repliku.

<table>
<tr><td width="50%"><img src="img/telefon.png" alt="Zprávy od Andy před korekturou"></td><td width="50%"><img src="img/akce.png" alt="Česká nabídka interakce u auta před korekturou"></td></tr>
<tr><td>Telefon a SMS. Zprávu od Andy v této betě opravujeme na „Jen jsem ti chtěla říct…“ a odpověď na „Nepokazím to. A nezapomenu. Díky.“</td><td>Interakce ve světě. Vydaná verze už místo „Klonový klíč“ používá „Zkopírovat klíč“.</td></tr>
</table>

<details>
<summary>Dialog s původním označením mluvčího</summary>

![Česká replika se jménem mluvčího ze starší verze](img/titulky.png)

Na snímku běžely pouze české titulky. Se zapnutým RozhraniCZ se u 14 rozpoznaných označení postav zobrazuje „Neznámý“ nebo „Neznámá“.

</details>

## Když něco nefunguje

- Ověř **English**, verzi hry, povolené nativní mody a přítomnost správného souboru `.csb` vedle každé DLL. Nemíchej soubory z různých verzí. Po změně restartuj hru.
- V souborech `RozhraniCZ.log` a `TitulkyCZ.log` ve složce `mods` hledej „Aktivni“. U rozhraní se po první shodě zvlášť zapíše překlad textu a prvku rozhraní.
- U nepodporované verze nebo při konfliktu s jiným módem se překlad nemusí zapnout. Při chybějící shodě zůstane původní text. Nepouštěj současně další mod, který mění stejnou část hry.
- Pro vypnutí ukonči hru a přepni příslušnou DLL v **Mods**. Pro odebrání přesuň dvojici souborů mimo `mods` a případně obnov původní jazyk.

[Chceš opravit konkrétní větu?](docs/KOREKTURY.md) V přiloženém editoru ji najdeš podle češtiny, ID nebo přesné anglické předlohy. [Chybu můžeš také nahlásit](https://github.com/tomik520i/vodka-gta6-cz/issues). Pomůže verze modu, snímek, název nabídky či mise, kdo mluví a ke komu. Před sdílením skryj osobní údaje. Nepřikládej celé herní soubory ani výpisy dialogů.

Nezávislý fanouškovský projekt bez spojení s Rockstar Games, Take-Two nebo autory VODKY.
