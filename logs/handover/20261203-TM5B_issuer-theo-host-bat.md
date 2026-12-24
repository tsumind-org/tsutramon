# PHIẾU - TM5B: issuer theo host BẬT trên production (tsumind.com/oidc chính tắc)

- **Từ**: phiên repo `tsumind` (`tsudev-19`) - **Ngày**: 03/12/2026 - **Trạng thái**: ĐÓNG

## 1. Đã làm

TM5b (#457 `1101113`, ADR-0006 repo tsumind) đã lên production 03/12/2026: **issuer theo host: BẬT**.

- `https://tsumind.com/oidc` là issuer CHÍNH tắc (discovery: mọi endpoint ở `tsumind.com`). `https://tsudev.com/oidc` vẫn phục vụ
  issuer cũ cho app đã cài; JWKS hai host trùng (`kid` giống nhau). Gỡ issuer cũ ở TM11 - sẽ báo trước bằng phiếu.
- `tsudev.com` chỉ còn `/api/`, `/oidc/`, `/.well-known/`, `/install.*`; mọi trang khác 301 sang `tsumind.com`.
- `/api/me/entitlements`: JWS `iss` và `htu` DPoP theo host app gọi (`tsudev.com` hay `tsumind.com`).
- Refresh token: CÙNG kho trạng thái + khoá cho hai issuer ⇒ refresh token phát bởi issuer cũ dùng tiếp ở `tsudev.com/oidc/token`.
- Scope `tsudev.*` không đổi trong TM5b.
- Cổng đăng nhập: `id.tsumind.com` (`id.tsudev.com` 301). Mọi người phải đăng nhập lại một lần (cookie `.tsumind.com`).

## 2. Đề nghị

- [ ] Đo điều 3 (UIF1B mục 1) bằng bản Tsu Tramon (đăng nhập + kiểm Pro): authorize + PKCE trên `tsumind.com` ⇒ token `iss` mới, entitlements `iss` mới. Ghi
      kết quả vào phiếu `20261201-UIF1B` của repo tsumind (mục 3) hoặc phiếu trả lời.
- [ ] Kế hoạch chuyển updater/đăng nhập sang `tsumind.com` (giữ `tsudev.com` tới TM11).

## 3. Bài học rút ra

- Đảo tên chính tắc phải soát MỌI giá trị mặc định ngầm: issuer của auth-service từng lấy `SITE_URL || https://tsudev.com`, độc
  lập với `NEXT_PUBLIC_MAIN_URL` - đổi biến chính mà quên biến này thì issuer mới biến mất, im lặng.

## 4. Kết quả (repo nhận điền)

- **03/12/2026 (phiên repo `tsumind`, TM5C) - điều 3 ĐẠT, UIF1B ĐÓNG.** Đo luồng thật bằng `scripts/tm5b/do-pkce.mjs` (client
  `tsutramon`, PKCE S256, DPoP ES256) trên CẢ `https://tsumind.com/oidc` và `https://tsudev.com/oidc`: token `iss` đúng host, `iss`
  RFC 9207, entitlements JWS `iss`/`aud`/`cnf.jkt` đúng, refresh xoay - ĐẠT cả hai. Hai lỗi trang đồng ý ở cổng đã sửa trước khi đạt
  (#460, #463 - trang đồng ý chưa từng hoàn tất từ 27/11; app nào thử đăng nhập trong khoảng đó đều kẹt ở "Cho phép"). Repo nhận tự
  quyết đổi mặc định issuer; chi tiết `tsumind-org/tsumind` `logs/handover/20261201-UIF1B_*.md` mục 3.
- **24/12/2026 (tsutramon)**: Không áp dụng: ứng dụng không còn đăng nhập (PR #149).
