# Jak opravit jednu větu nebo projít celý překlad

Použij Python 3.10 nebo novější. Vše běží lokálně se standardní knihovnou. Rozbal vydání do samostatné pracovní složky a otevři v ní PowerShell. Příklady předpokládají, že máš vedle sebe složky `mods` a `tools`. Pokud se Python u tebe spouští příkazem `python`, nahraď jím `py -3`.

Pracuj s kopií. Výstupní soubory musejí mít nové jméno. Nástroj odmítne přepsat existující soubor. Při instalaci opraveného slovníku musí být hra vypnutá.

## 1. Najdi zprávu od Andy

```powershell
py -3 tools/korektura.py overit mods/RozhraniCZ.csb
py -3 tools/korektura.py vypsat mods/RozhraniCZ.csb --id EB2C3A0A --ven andy.jsonl
```

Soubor `andy.jsonl` otevři v editoru s UTF-8. Na každém řádku je jeden objekt JSON. Neměň pole `id`. Uprav jen hodnotu `text`. V této verzi začíná zpráva „Ahoj, to jsem já. Jen jsem ti chtěla říct…“. Můžeš zkusit třeba „Ahoj! Jen jsem tě chtěla poprosit, ať to s mojí kámoškou nepokazíš.“

Pokud ID neznáš, můžeš dohledat část českého znění. Hledání nerozlišuje velká a malá písmena. Přesná anglická předloha se naopak musí shodovat včetně všech mezer, velikosti písmen a značek.

```powershell
py -3 tools/korektura.py vypsat mods/RozhraniCZ.csb --text "mojí kámoškou" --ven hledani.jsonl
py -3 tools/korektura.py vypsat mods/RozhraniCZ.csb --original "Camera" --ven kamera.jsonl
```

Výraz „Camera“ má několik ID. V telefonu znamená fotoaparát, jinde herní kameru. V souboru oprav nech pouze řádky, které skutečně chceš změnit.

## 2. Vytvoř a zkontroluj vlastní slovník

Po uložení změn spusť

```powershell
py -3 tools/korektura.py upravit mods/RozhraniCZ.csb andy.jsonl --ven RozhraniCZ.csb
py -3 tools/korektura.py overit RozhraniCZ.csb
```

Nový soubor vznikne v pracovní složce. Vypni hru, původní `RozhraniCZ.csb` ze složky Vodky zazálohuj jinam a na jeho místo dej novou verzi. DLL zůstává stejná. Po spuštění zkontroluj konkrétní obrazovku, délku věty a ikony tlačítek. Při návratu ke staré verzi stačí vrátit zálohu ze stejného vydání.

## 3. Uprav titulky podle rodu

```powershell
py -3 tools/korektura.py vypsat mods/TitulkyCZ.csb --text "Drž kurva hubu." --ven repliky.jsonl
```

Stejná česká věta může odpovídat několika různým předlohám. Když není jasné, která zazněla, přejdi k místnímu záznamu níže. Změna jedné předlohy se projeví všude, kde ji hra použije.

| Pole | Co znamená |
| --- | --- |
| `id` | Stabilní otisk předlohy. U rozhraní mu předchází také osmimístné ID a dvojtečka |
| `text` | Výchozí znění při neznámém mluvčím |
| `zena` | Varianta pro rozpoznanou mluvčí |
| `muz` | Varianta pro rozpoznaného mluvčího |

Pokud na rodu nezáleží, oprav u repliky všechna tři pole stejně. Pro rozdílné tvary můžeš použít „Je to za mnou.“, „Zvládla jsem to.“ a „Zvládl jsem to.“ Rod mluvčího automaticky neurčuje rod oslovené osoby.

```powershell
py -3 tools/korektura.py upravit mods/TitulkyCZ.csb repliky.jsonl --ven TitulkyCZ.csb
py -3 tools/korektura.py overit TitulkyCZ.csb
```

### Jak určit přesnou předlohu titulku

Při vypnuté hře vytvoř vedle `TitulkyCZ.dll` prázdný soubor `TitulkyCZ.trace`. Při příštím spuštění se do `TitulkyCZ.log` zapíše omezená série ukázek s ID mluvčího, zvolenou variantou, originálem a překladem. Dlouhé ukázky se mohou zkrátit. Záznam obsahuje spoilery. Uchovej ho jen pro sebe a po kontrole odeber soubor `.trace`. Při dalším startu se log obnoví. Tohle trasování je určené pouze pro repliky.

## 4. Hromadná kontrola

```powershell
py -3 tools/korektura.py vypsat mods/RozhraniCZ.csb --vse --ven rozhrani.jsonl
py -3 tools/korektura.py vypsat mods/TitulkyCZ.csb --vse --ven dialogy.jsonl
```

Výpis dialogů má přes 466 tisíc řádků. Pro běžnou práci je praktičtější hledat přes `--text` a sdílet pouze vlastní změněné řádky. Při nové verzi znovu vyhledej příslušné ID a porovnej znění, aby stará úprava nepřepsala pozdější opravu.

- Zachovej všechny značky jako `~INPUT_SPRINT~`, `~o~`, `~s~`, `~n~`, ikony a číslice ve stejném pořadí. Nesmaž mezeru mezi ikonou a popiskem.
- Každá položka je na jednom řádku. Pro uvozovky uvnitř JSON řetězce použij `\"`. Ulož jako UTF-8.
- Opravy musí vycházet ze stejné verze slovníku. Kontrola hlídá povinná pole, ID, značky, číslice, délku dat, CRC32 a zpětné načtení. Gramatiku, kontext a zalomení musí posoudit člověk.
- Slovníky v tomto vydání obsahují otisky předloh a česká znění. Z otisku nelze vypsat původní větu. Editor upravuje existující klíče a nepřidává nový obsah hry.
