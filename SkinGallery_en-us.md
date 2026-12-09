**[Tiếng Việt](./KhoGiaoDien.md) | English** · [Home](./README_en-us.md) · [FAQ](./Help_en-us.md) · [Skin making-up tutorial](./SkinTutorial_en-us.md)

# Skin gallery - TsuTramon

This page opens from the **Download more skins** link in the **Change Skin** dialog (when the interface language is not Vietnamese).

## Skins included in every release

Every TsuTramon release ships the skins below in the `skins` folder next to `TsuTramon.exe`. The images are the backgrounds used when **Show More Info** is on (`background_l`); text and numbers are drawn by the program at run time.

| Folder name | Background | Notes |
|---|---|---|
| `01_CuTsuMIND_Sang` | ![](./Screenshots/skins/01_CuTsuMIND_Sang.png) | **Default skin** - TsuMIND owl, light background |
| `02_LogoTsuTramon_Toi` | ![](./Screenshots/skins/02_LogoTsuTramon_Toi.png) | TsuTramon logo, black background |
| `03_VongMang_Toi` | ![](./Screenshots/skins/03_VongMang_Toi.png) | TsuMIND logo, dark background |
| `04_DoThi_Sang` | ![](./Screenshots/skins/04_DoThi_Sang.png) | Network graph, light background; also shows GPU and disk (`skin.xml`) |
| `05_DoThi_Toi` | ![](./Screenshots/skins/05_DoThi_Toi.png) | Network graph, dark background; also shows GPU and disk (`skin.xml`) |
| `06_GonNgang_Sang` | ![](./Screenshots/skins/06_GonNgang_Sang.png) | Compact, icon style |
| `07_GonDoc_Sang` | ![](./Screenshots/skins/07_GonDoc_Sang.png) | Vertical |
| `08_OMau_Toi` | ![](./Screenshots/skins/08_OMau_Toi.png) | Coloured CPU/RAM tiles |
| `09_HoDem_Toi` | ![](./Screenshots/skins/09_HoDem_Toi.png) | Dark background |
| `10_HoaDao_Sang` | ![](./Screenshots/skins/10_HoaDao_Sang.png) | |
| `11_VuTru_Toi` | ![](./Screenshots/skins/11_VuTru_Toi.png) | Dark background |
| `12_MeoDen_Toi` | ![](./Screenshots/skins/12_MeoDen_Toi.png) | Dark background |
| `13_DongCo_Sang` | ![](./Screenshots/skins/13_DongCo_Sang.png) | |

Folder names follow `<order>_<description>_<Sang|Toi>` (the number keeps the list order; `Sang`/`Toi` mean light/dark background). Skins `01` to `05` are designed by TsuMIND (source images and generator scripts in `tools/skin_assets/`: `make_skins.py`, `make_skins_dothi.py`). Skins `06` to `13` are inherited from the original TrafficMonitor project (see [NOTICE.md](./NOTICE.md)). Since V1.90-vn, four third-party skins featuring cartoon characters (`0_MacDinh`, `MacDinh2`, `GiaoDien01`, `GiaoDien02`) are no longer bundled.

Since 26.12 (SK1) the bundled skins use the names above (previously `0_tsumind_Cu`, `tsumind_*`, `GiaoDien03`...`GiaoDien11`). TsuTramon switches the selected skin to its new name and keeps your colours; leftover old-name folders from extracting over an older version are removed at startup (only when the new-name folder exists and the old one contains no files you added; skins you installed yourself are never touched).

## Installing more skins

1. Each skin is **a folder** containing `skin.xml` or `skin.ini` plus the background images `background.bmp`/`background.png` (normal window) and `background_l.bmp`/`background_l.png` (when **Show More Info** is on).
2. Copy the whole skin folder into the `skins` folder next to `TsuTramon.exe`.
3. Right-click menu → **Other Functions** → **Change Skin...**, select the new skin and click **OK**.

> ⚠️ A skin contains only images and plain-text configuration files, never executable code. Still, only download skins from sources you trust, and never run `.exe`/`.bat` files bundled with a skin package.

## Making your own skin

See the [Skin making-up tutorial](./SkinTutorial_en-us.md): layout, item coordinates, text colours, transparent PNG backgrounds and how to test.

## Contributing a skin

Have a skin to share? Open an [issue](https://github.com/tsumind-org/tsutramon/issues) or a pull request adding the skin folder to `tsutramon/skins`, with:

* background images you designed yourself or have the right to redistribute (no third-party logos, characters or copyrighted artwork);
* your name in `skin_author` of the configuration file;
* agreement to release it under the project licence ([LICENSE](./LICENSE)).
