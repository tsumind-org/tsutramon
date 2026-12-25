# PLAN - tsutramon (TsuTramon)

Kế hoạch theo Phase (`.standards/docs/AGENT_PROTOCOL.md` mục 4.1-4.3). Nguồn sự thật cho phiên sau; hàng đợi việc nhỏ và
lịch sử ở `logs/STATE.md`. Mỗi Phase một ngữ cảnh; xong Phase thì đánh `[x]`, cập nhật STATE, commit rồi dừng.

## Phase TM7 - [XONG 01/12/2026] Đổi tên TsuDEV → TsuMIND (phiếu `logs/handover/20261130-TM7_doi-ten-tsudev-tsumind.md` + TMD1 + ACC1R)

- [x] B11 URL GitHub `tsudev-org` → `tsumind-org`, bộ quy ước v10.7.0 - PR #112 (phiên điều phối)
- [x] B0 Bộ quy ước `v10.10.0` (`tsumind-org/tsumind-standards`), `scripts/sync-standards.sh` theo bản trung tâm
- [x] B1 Kiểm kê: 1382 dòng `tsu ?dev` (`NAMING_LEGACY=full`, 01/12/2026, gồm `logs/`) → 0 dòng ngoài allowlist/TMNC-EXCEPTION
- [x] B2 `allowlist-legacy.txt`: lịch sử, tên thế hệ cũ, kênh cập nhật bản đã cài, định danh gắn máy chủ OIDC (TM5), tên bất khả xâm phạm
- [x] B3 Hiển thị: `TsuMIND`, `TsuTramon` (viết liền) trong UI 20 gói ngôn ngữ, `.rc` (ProductName/CompanyName/bản quyền),
      tài liệu, website (`og:site_name`, title `… | TsuMIND`), ảnh Giới thiệu, og-image
- [x] B4 Định danh code: `TSUMIND_HOME_URL`, `TSUTRAMON_DONATE_URL`, `FORK_TSUMIND_*`, `IDS/TXT/IDC_*_TSUMIND*`,
      `SignOutTsuMindAccount`, `PathIfTsuMindUrl`; skin `tsudev_*` → `tsumind_*` (`git mv`) + bước chuyển
      `LegacyNames::MigrateSkinName` (cấu hình `skin_selected`, `skin_name_*_mode`, mục `[skin_<tên>]`; mục cũ giữ tới TM11)
- [x] B5 Logo: ảnh gốc sản phẩm = huy hiệu TsuMIND; sinh lại icon exe/khay (≥ 3:1 ĐẠT), favicon, PWA, og-image, ảnh
      Giới thiệu, skin `tsumind_Logo`; chân trang web dùng biểu tượng TsuMIND `symbol-32/64`
- [x] B6 Không có `/home/devtsuitstmy` (0 dòng)
- [x] B7 CI: `NAMING_LEGACY=full NAMING_STRICT=1 .standards/scripts/check-naming.sh` trong `standards.yml`
- [x] B8 Định danh app: exe/`%AppData%`/Run/tác vụ/mutex/lớp cửa sổ đã là `TsuTramon`/`tsutramon` từ P5 (không chứa
      `tsudev`); ProductName `Tsu Tramon` → `TsuTramon` (+ `kLegacyProductNames` để vẫn nhận bản 2401-2502); khoá ký/updater không đổi
- [x] B9 Tên miền: `tramon.tsumind.com` (Pages, phiên điều phối gắn 01/12/2026, 200) - URL app gom ở `ForkConfig.h`
      (host tin cậy thêm tên mới, giữ cũ), website `site`/canonical/sitemap/robots/security.txt/og; `tsumind.com` cho trang
      chủ, Điều khoản, Quyền riêng tư; deploy qua `scripts/deploy-website.sh` (`--kiem` chỉ-đọc, ghim account)
- [x] ACC1R: tiền tố tin cậy `tsumind-org/tsutramon` đã có (#112); manifest ký vẫn ghi tiền tố `tsudev-tsudev/...` vì bản
      <= 26.11.1202 chỉ tin tiền tố đó (`TSUMIND_MIGRATION.md` 0.6.1 điểm 6) - test âm giữ nguyên
- [x] Deploy website + đo `tramon.tsumind.com` (01/12/2026, `8c956dc`): 200 như host cũ, chứng chỉ đúng tên, đủ header bảo mật
- [x] B13 Báo về: mục 7 phiếu TM7, mục 5 phiếu TMD1 (miễn trừ 301: không có trên `tramon.*`), mục 4 AM1, ACC1R; nhắn phiên điều phối

Tiêu chí nghiệm thu: mục 6 phiếu TM7 + mục 4 phiếu TMD1.

## Phase SK1 - Logo mới chú cú ô bo góc + chuẩn hoá tên thư mục skins (chủ dự án yêu cầu 10/12/2026)

- [x] Ảnh thô `logo-tsutramon.png` (gốc repo) → `assets/brand/source/raw/`; `tools/brand/prepare_source.py` tách nền sáng +
      bóng đổ bằng khớp hình học ô bo góc (mép khử răng cưa, không viền trắng) + siêu phân giải EDSR x4 → ảnh gốc 1024 RGBA
- [x] `build_brand.py` nhận ảnh gốc có alpha; đo lại `mark_box`/`mark_small_box`, `logo_accent`; sinh lại icon exe/khay
      (`check_tray_icons.py` ≥ 3:1 ĐẠT), ảnh Giới thiệu, favicon/PWA/og-image, `brand/*.{png,webp,avif}`; skin Logo + Đồ thị
- [x] 13 skin đi kèm → `<NN>_<TenMoTa>_<Sang|Toi>` (`git mv` thư mục + ảnh xem trước); `LegacyNames::kSkinRenames` đi
      thẳng tới tên cuối (cả `tsudev_*`, `tsumind_*`, `GiaoDien*`); dọn thư mục tên cũ còn sót khi khởi động
      (`ShouldRemoveObsoleteSkinFolder`: chỉ khi có tên mới, không đang chọn, chỉ tệp của bản phát hành) + test
- [x] Tài liệu: Kho giao diện vi/en, hướng dẫn tạo skin, README, `assets/brand/README.md`, AGENTS B.3/B.4, UpdateLog
- [x] PR #137 xanh 17/17 + rà độc lập opus (vá: không xoá skin đã gỡ, bỏ qua junction, mục ini tên cũ mới nhất thắng) +
      gộp `6a599f1`; deploy website 10/12/2026 (`scripts/deploy-website.sh`, tầng 1) - production khớp bản build
- [x] Thử thật trên Windows (artifact CI của `6a599f1`): icon exe/khay mới, danh sách skin 01-13 đúng thứ tự, đổi skin,
      nâng cấp từ 26.12.0101 giải nén đè (thư mục tên cũ tự dọn, skin đang chọn giữ màu) - ĐẠT 10/12/2026: 0101 + cấu hình
      chủ máy (`tsudev_Logo`, mục màu đánh dấu đỏ) → chép đè exe CI + `skins/` của `6a599f1`: 26 thư mục → còn 13 (01-13),
      hộp Kho Giao diện liệt kê đúng thứ tự, chọn sẵn `02_LogoTsuTramon_Toi` giữ chữ đỏ, đổi 08 rồi về 02 ĐẠT; icon exe +
      5 kiểu icon khay là chú cú mới (trích từ tài nguyên exe). Kịch bản `%TEMP%\tsutramon-thu\sk1\thu_sk1.ps1` (chạy bản thử
      NGOÀI `%TEMP%` - app buộc lưu AppData khi nằm trong Temp)

Tiêu chí nghiệm thu: CI xanh (gồm "Kiểm thử C++" LegacyNames, build `/WX`), `build_brand.py --check` khớp, website
production hiện favicon/og mới, thử thật Windows ĐẠT.

## Lộ trình sau SK1 (đối soát 29 phiếu tồn 10/12/2026 - mỗi Phase một ngữ cảnh, làm từ trên xuống)

> TM5 (đổi issuer OIDC) **THAY bằng NB1** - ADR-0008 bỏ tài khoản/đăng nhập (phiếu NB1R); phiếu TM5B chỉ còn là thông tin.

- [x] **Phase QU1 - Đồng bộ bộ quy ước** v10.11.0 → **v13.74.0** (10/12/2026; v13.75.0 của HD-0119 chưa phát hành) (`scripts/sync-standards.sh --ref <nhãn>`, hai lượt, đọc
      "Hướng dẫn nâng cấp" từng bản) + áp quy trình: HD3, KN9R, HD-0025, HD-0059 (tự duyệt/gộp, 4 rào chắn), DP-0001 (mã phiếu),
      DP-0002 (team `maintainers`, CODEOWNERS), DP-0004 (kho bí mật `tsu-kv`), CT0 (bố cục thư mục), WR1 (an toàn ổ đĩa), NN1/UT1
      (khai nền tảng: website → Windows; Linux/macOS dừng), LO-0023 (link-check đỏ theo lịch). Điền "Kết quả" từng phiếu.
- [x] **Phase HD-0119 - Logo không nền, không chữ** (10/12/2026, bộ quy ước **v13.76.1**): chủ dự án chốt giữ viền trắng và yêu
      cầu không cắt tai cú ở đâu; cổng `check-logo-nen.py` trong CI; icon hệ điều hành trên ô xanh đặc; ảnh "Cửa sổ nổi" trên
      website/README thay bằng ảnh dựng skin 02; phiếu `WEB` gửi website chính, `HD-0137` gửi bộ quy ước. Còn: xem icon thật
      trên Windows ở lần thử bản phát hành kế (kèm chụp lại ảnh cửa sổ nổi thật).
- [x] **Phase NB1 - Dữ liệu tuyệt đối ở thiết bị** (10/12/2026, PR #149; NB1R + HD-0098): gỡ tài khoản, TsuMIND Pro, tra IP
      công cộng; liên kết ngoài qua danh sách trắng + xác nhận; nút Ủng hộ; `network-egress.json` trong CI; ADR-0003. Thử
      thật Windows ĐẠT. Còn cho lần phát hành kế: đo proxy + thử ngắt mạng; nhãn "Ngôn ngữ" ở Cài đặt chung bị cắt (lỗi có
      sẵn, VI1 gỡ ô chọn ngôn ngữ).
- [ ] **Phase TM9 - TsuDEV → TsuMIND phần còn lại**: HD-0062 (tài nguyên nền
      tảng): 24/12/2026 ba tên miền đã sang Pages `tsumind-tramon` (XD-0093); dự án cũ chỉ còn chuyển hướng 301, giữ vĩnh viễn.
      Còn TM11: bỏ `*.tsudev.com` khỏi ứng dụng, từ khoảng 31/12/2026.
      HD-0007, DP-0005, HD-0027, DP-0006 đóng 24/12/2026.
- [x] **Phase CN1 - Cài đặt + cập nhật một chạm** (mã đã vào `main` qua #175; bộ cài `.exe` + chỉ x64: ADR-0005; #173 đã gộp; v26.12.2402 công bố 24/12/2026; thử thật trên Windows của CI 24/12/2026 bắt được lỗi khoá ảnh skin, sửa ở 26.12.2403, công bố cùng ngày): HD-0071 + DP-0003 (cài theo người dùng
      vào `TsuMIND`, `install_scope`, `silent_update`), HD-0083 (`version_raise` CI), HD9R (huy hiệu bản cũ `update_gate.badge`),
      KN5R (một target x64, ARM64 chạy tay - đổi từ `arm64ec`, ADR repo).
- [x] **Phase VI1 - Chỉ tiếng Việt** (#175, phát hành trong 26.12.2402) (HD-0018, ADR-0021): 24/12/2026 chủ dự án quyết chỉ còn tiếng Việt: đã gỡ mọi gói ngôn ngữ khác, `*_en-us.md`,
      nội dung cập nhật tiếng Anh, dòng người dịch ở hộp Giới thiệu. Bản 26.12.0101 đặt giao diện ngôn ngữ khác sẽ mở liên kết trợ giúp 404.
- [x] **Phase HH1 - Huy hiệu + rà quét bảo mật** (#175; rà quét 24/12/2026): HH1 + HD4R (kế hoạch huy hiệu chi phí 0, mục `## Kế hoạch huy hiệu`),
      `docs/THREAT_MODEL.md` (khoảng trống NN1), RQ1 (rà quét sâu, dọn cảnh báo
      Code scanning #13...).
- [x] **Phase WR1 - Cảnh báo ổ đĩa** (mã đã vào `main` qua #175; 24/12/2026 thấy cảnh báo và nhóm Ổ đĩa đúng trên app thật ở Windows của CI) (phiếu `20261128-WR1-TRAMON`, `DISK_AND_WSL_SAFETY.md` D1-D3): cảnh báo khi ổ hệ thống trống
      < 15% (ngưỡng cấu hình được) và `ext4.vhdx` tăng nhanh; hiện `MSFT_PhysicalDisk.HealthStatus` qua CIM/WMI, không cần Admin; logic
      ngưỡng tách header thuần + test bộ đọc giả lập. Thử thật trong Sandbox, KHÔNG `wsl --shutdown` trên máy agent.
- [x] **Phát hành kế** sau CN1 + NB1 + VI1: 26.12.2402, 24/12/2026 (TM11 theo phiếu riêng).
- [~] **Phase DL1 - Dữ liệu về đúng chỗ chuẩn** (mã xong, chờ phát hành cùng bản kế) (`INSTALL_LOCATIONS.md` mục 2, 6; DP-0003): chuyển `%APPDATA%\tsutramon` sang `%APPDATA%\TsuMIND\TsuTramon`;
      lần chạy đầu chép dữ liệu cũ, giữ bản cũ, test nâng cấp và bài thử thật, PR riêng.
      Nhật ký bản kế phải ghi: chỗ dữ liệu mới; chuyển từ bản di động sang bộ cài thì chép vào `%APPDATA%\TsuMIND\TsuTramon`; quay về bản cũ rồi lên
      lại thì dữ liệu ghi trong lúc dùng bản cũ không được chép sang.

- [x] **Phase CN2 - Không tắt được kiểm bản mới** (mã xong 25/12/2026, chờ nhật ký của bản kế) (APP_INTEGRITY 2.2, HD-0261; làm cùng lần phát hành kế): hai chỗ trong Cài đặt chung đang cho
      người dùng bỏ qua cập nhật bắt buộc: "Chế độ ngoại tuyến hoàn toàn" (`offline_mode`, chặn trong `CCommon::GetURL` và `CheckUpdate`) và
      ô "kiểm bản mới khi mở" (`check_update_when_start`). Phương án: gỡ cả hai, khoá cấu hình cũ đọc rồi bỏ qua; máy không có mạng vẫn dùng bình thường.
      Sửa cùng lượt vì đang hứa công khai: `PRIVACY.md` dòng 15 và 26, `Help.md` dòng 151, website `index.astro` và `privacy.astro`,
      `docs/THREAT_MODEL.md`, `docs/certification/microsoft-store.md` dòng 45, chuỗi ở `language/Vietnamese.ini`, điều khiển trong `tsutramon.rc`.
      Nhật ký cập nhật phải nói rõ vì người đang bật công tắc sẽ thấy app gọi `github.com` trở lại.

## Phase TM7b - Phần chờ của TM7 (làm ngay khi điều kiện đạt, không chờ phiếu mới)

- [~] **TM5 - máy chủ đăng nhập** (THAY bằng Phase NB1 10/12/2026 - giữ ghi chú dưới để tham khảo): mở khoá khi discovery `https://<máy chủ mới>/oidc/.well-known/openid-configuration`
      trả `issuer` mới (01/12/2026 18:20 và 23:10: `tsumind.com` vẫn trả issuer `https://tsudev.com/oidc`; scope
      `tsumind.entitlements` đã có song song `tsudev.entitlements`). Việc: đổi một lượt
      `FORK_TSUMIND_OIDC_*`, `FORK_TSUMIND_ENTITLEMENTS_URL`, `FORK_TSUMIND_PRO_URL_PREFIX`, `FORK_TSUMIND_HTTPS_ORIGIN`,
      `ProNet::kHost`, scope `tsudev.entitlements` (nếu máy chủ đổi), và định danh cục bộ gắn phiên: mục `[tsudev_account]`
      → `[tsumind_account]` (đọc cũ nếu mới trống), tệp đệm `tsudev_entitlement.jws`/`tsudev_jwks.json`, mục Credential
      Manager `tsudev/tsutramon/refresh_token` (phiên cũ của issuer cũ thì đăng nhập lại); sửa test Pro*; bỏ mục 4, 7 của
      `allowlist-legacy.txt`; PRIVACY*.md.
      Trả lời phiên tsudev (02/12/2026): issuer mới bật ở **TM5b của repo tsudev** (chưa có ngày, sẽ nhắn khi bật; backend
      đã chạy 2 provider theo host, Worker frontend còn ghim `tsudev.com`). Issuer cũ giữ song song, không hạn tắt trong TM5
      (`tsudev.com/oidc/*`, `/api/*` miễn 301); chung kho grant + chung JWKS ES256; token opaque không gắn `iss` ⇒ refresh
      token cũ vẫn dùng được theo mã (chưa đo production, TM5b đo) - khuyến nghị refresh ở token endpoint của issuer đã cấp.
      Sau TM5b: lấy `jwks_uri` từ discovery `tsumind.com/oidc` (dạng `https://tsumind.com/oidc/jwks`, khoá trùng), entitlements
      `https://tsumind.com/api/me/entitlements` (JWS `iss`/DPoP `htu` theo host gọi). Scope `tsudev.entitlements` giữ tới TM11
      (song song `tsumind.entitlements`) ⇒ app mới nên xin `tsumind.entitlements`. Gợi ý TM5: phiên cũ (issuer
      `tsudev.com`) refresh ở `tsudev.com/oidc/token` thay vì bắt đăng nhập lại.
      **Ràng buộc DL1** (`TSUMIND_MIGRATION.md` 0.5.1, phiếu `20261202-DL1`): `[tsudev_account]`, `tsudev_entitlement.jws`,
      `tsudev_jwks.json`, Credential Manager `tsudev/tsutramon/refresh_token` là định danh nơi lưu ⇒ đổi trong PR riêng (không gộp
      đổi chữ), đọc tên cũ khi tên mới trống, chép refresh token sang đích mới (giữ đích cũ tới TM11), test nâng cấp từ 26.12.0101.
- [x] **Đo lại bằng chứng `/security/` trên host mới** (01/12/2026): `tramon.tsumind.com` SSL Labs A+ 4/4 địa chỉ,
      Observatory A+ 140 (12/12); `trust.json` trỏ host mới, bỏ `^docs/security/trust.json:` khỏi allowlist.
- [ ] **B10 gói**: winget ID mới `tsumind.TsuTramon` (nộp 24/12/2026: winget-pkgs #516039, đã nâng lên 26.12.2403, chờ Microsoft duyệt; #477193 đã đóng; duyệt xong thì gửi phiếu WEB cho lệnh winget (HD-0217) và thêm winget vào `version_raise` (HD-0083)), `packaging/package.json`; Scoop `tsutramon` (phiếu TM1 ở `scoop-bucket`). Updater: kênh vẫn là GitHub Releases
      (`version_signed.xml` ký ECDSA) - không cần kênh `*.tsumind.com`, không cần bản cầu nối.
- [x] **Email** `security@tsumind.com` ở `SECURITY.md`, `security.txt`, trang `/security/` (24/12/2026; hộp thư nhận từ 06/12/2026 theo `EMAIL.md`).
- [x] **Skin `tsumind_VongMang`** (01/12/2026, chủ dự án ủy quyền): avatar mới = vòng mạng cũ + dấu cú TsuMIND
      (`tools/skin_assets/make_vong_mang_avatar.py`), không còn chữ "tsudev_"; sinh lại skin.
- [x] 👤 Token Cloudflare riêng của dự án (chủ dự án tạo 01/12/2026, quyền 600, `--kiem` ĐẠT): `~/.config/tsumind/tsutramon-cloudflare.env` (`CLOUDFLARE_API_TOKEN`, quyền
      `Account > Cloudflare Pages: Edit`, hạn 30-90 ngày) - tạm dùng thư mục wrangler riêng của dự án.
- [ ] **TM11**: bỏ host `tramon.tsudev.com`/`trafficmonitor.tsudev.com` khỏi `FORK_TRUSTED_HOSTS`, bỏ đọc mục
      `[skin_tsudev_*]`, gỡ custom domain cũ (phiên điều phối).

## Hàng đợi sau TM7 (chi tiết ở `logs/STATE.md`)

- [x] BQ1 trang Bản quyền (tác giả gốc đồng tác giả, contributors, danh sách phiên bản) - XONG 01/12/2026, PR #119
- [x] PRO3 Pro là gói tự nguyện ủng hộ tác giả - XONG 01/12/2026 (màn Pro 3.7.3, hộp thoại 7.6 bỏ Q3, `/ung-ho/` bỏ QR, README)
- [x] P10 **xuất lịch sử CSV** (PR #127, 01/12/2026) (miễn phí, chạy hoàn toàn trên máy) - chủ dự án chốt 01/12/2026: CHỈ xuất CSV; bỏ đồng bộ TsuMIND Sync và thông báo nhiều thiết bị 7.3 (Q3 đã bỏ khỏi Pro)
- [x] Phát hành bản kế (mang tên TsuTramon/TsuMIND) - **TsuTramon 26.12.0101** (01/12/2026, PR #128, thẻ ký `v26.12.0101`)

## Kế hoạch huy hiệu

Theo `CERTIFICATION.md` mục 3 (phiếu HH1, HD4R). Điểm Scorecard đo ngày 22/12/2026.

| Mã | Huy hiệu | Trạng thái | Hồ sơ | Hạn | Người làm |
| --- | --- | --- | --- | --- | --- |
| C1 | OpenSSF Best Practices | không áp dụng: giấy phép Anti 996 không phải giấy phép FLOSS được chương trình công nhận | `docs/THREAT_MODEL.md` mục 3 | - | - |
| C2 | OpenSSF Scorecard | đạt 8.1; cảnh báo còn lại có lý do | `docs/THREAT_MODEL.md` mục 3 | mỗi lần rà quét | agent |
| C3 | Chứng thực build + SBOM | đạt từ các bản đã phát hành | `SECURITY.md` | mỗi bản | agent (CI) |
| C4 | Microsoft Store | đã nộp 26.12.2402 ngày 24/12/2026, chờ duyệt (ADR-0006) | `docs/certification/microsoft-store.md` | xem kết quả từ 27/12/2026 | agent |
| C5 | winget / Scoop | Scoop đạt; winget `tsumind.TsuTramon` đã nộp (#516039), chờ duyệt | phiếu DP-0006 | bản kế | 👤 + agent |
| C6 | Ký mã SignPath Foundation | không áp dụng: chương trình đòi giấy phép được OSI công nhận | `SECURITY.md` | - | - |
| C7 | WDSI (báo nhầm) | theo dõi, chỉ nộp khi bị gắn cờ | `docs/store/antivirus.md` | khi có cờ | agent + 👤 |
| C9 | Search Console + Bing | website có sitemap, robots, canonical, og | `website/public/robots.txt` | cùng phiên điều phối | phiên điều phối + agent |
| C10 | Nhãn hiệu | không áp dụng: có phí (nguyên tắc chi phí 0) | - | - | - |
| C11 | Quyền tác giả | không áp dụng: có phí (nguyên tắc chi phí 0) | - | - | - |
