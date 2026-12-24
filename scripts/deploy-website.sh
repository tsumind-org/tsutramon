#!/usr/bin/env bash
# deploy-website.sh - đưa website/ (tramon.tsumind.com) lên Cloudflare Pages.
#
#   scripts/deploy-website.sh --kiem   chỉ đọc: đúng tài khoản, dự án Pages tồn tại, có đủ tên miền; không ghi gì
#   scripts/deploy-website.sh          kiểm như trên, build (npm run build) rồi deploy nhánh main
#
# Thông tin xác thực theo tầng (SECURITY_BASELINE mục 12.6, ADR-0003 bộ quy ước, phiếu TK1):
#   - Tầng 0 (đích chuẩn): CI - job `deploy` của workflow website.yml, environment `production`, secret CLOUDFLARE_API_TOKEN của
#     repo này; script nhận token qua biến môi trường khi chạy trong GitHub Actions.
#   - Tầng 1 (máy agent, xem trước/khẩn cấp) - bó `cloudflare-tsumind-pages` (Account API token "Cloudflare Pages: Edit"
#     + CLOUDFLARE_ACCOUNT_ID). Ưu tiên lấy từ kho, không ghi đĩa (ADR-0007, DP-0004):
#       tsu-kv --tai-khoan may-agent-ghi chay cloudflare-tsumind-pages -- scripts/deploy-website.sh --kiem
#     Dự phòng: tệp ~/.config/tsumind/cloudflare-tsumind-pages.env (KEY=VALUE, 600).
#     Lấy từ môi trường thì BẮT BUỘC có cả CLOUDFLARE_ACCOUNT_ID để đối chiếu tài khoản ghim bên dưới.
#   - Tầng 2 (token riêng dự án): KHÔNG dùng - website chỉ là Pages, Cloudflare không cô lập Pages theo dự án
#     (12.6 ý 1); không có R2/zone riêng/dữ liệu cá nhân.
# Agent không tự tạo/xoay token. KHÔNG `wrangler login/logout`, không dựa vào phiên đăng nhập chung. Không in giá trị token.
set -euo pipefail

ACCOUNT_ID=9541f44e84433a32b013ec31bae14848     # ghim: tài khoản của token khác giá trị này thì dừng
# Đang chuyển sang dự án Pages mới (HD-0062, ADR-0029 mục 2.2): deploy cùng một bản lên CẢ HAI tới khi mọi tên miền đã gắn vào dự án
# mới. KHÔNG BAO GIỜ xoá dự án cũ: tên *.pages.dev là toàn cầu, xoá là nhả cho người khác chiếm.
PROJECT=tsudev-trafficmonitor                   # TMNC-EXCEPTION: dự án Pages cũ, giữ vĩnh viễn (ADR-0029 mục 5.2)
PROJECT_MOI=tsumind-tramon
DOMAINS=(tramon.tsumind.com tramon.tsudev.com)  # TMNC-EXCEPTION: tên miền cũ giữ song song tới TM11
TIER1_FILE="$HOME/.config/tsumind/cloudflare-tsumind-pages.env"

cd "$(git rev-parse --show-toplevel)/website"
if [[ "${GITHUB_ACTIONS:-}" == "true" ]]; then
  [[ -n "${CLOUDFLARE_API_TOKEN:-}" ]] || { echo "CI: thiếu secret CLOUDFLARE_API_TOKEN (environment production)." >&2; exit 1; }
  echo "Tài khoản: tầng 0 - secret của environment production (CI)"
elif [[ -n "${CLOUDFLARE_API_TOKEN:-}" ]]; then
  [[ -n "${CLOUDFLARE_ACCOUNT_ID:-}" ]] || { echo "Có CLOUDFLARE_API_TOKEN trong môi trường nhưng thiếu CLOUDFLARE_ACCOUNT_ID - dừng (chạy qua: tsu-kv ... chay cloudflare-tsumind-pages -- ...)." >&2; exit 1; }
  echo "Tài khoản: tầng 1 - bó cloudflare-tsumind-pages từ môi trường (tsu-kv chay, không ghi đĩa)"
elif [[ -f "$TIER1_FILE" ]]; then
  unset CLOUDFLARE_API_TOKEN CLOUDFLARE_ACCOUNT_ID
  set -a; . "$TIER1_FILE"; set +a
  [[ -n "${CLOUDFLARE_API_TOKEN:-}" ]] || { echo "$TIER1_FILE thiếu CLOUDFLARE_API_TOKEN." >&2; exit 1; }
  echo "Tài khoản: tầng 1 ($TIER1_FILE)"
else
  echo "Thiếu token tầng 1 $TIER1_FILE (chủ dự án tạo theo ADR-0003: Account API token, Cloudflare Pages: Edit)." >&2
  exit 1
fi
# Tệp/secret có khai tài khoản thì phải trùng giá trị ghim (12.6 ý 2).
if [[ -n "${CLOUDFLARE_ACCOUNT_ID:-}" && "$CLOUDFLARE_ACCOUNT_ID" != "$ACCOUNT_ID" ]]; then
  echo "Tài khoản của token khác tài khoản ghim của repo - dừng, không deploy." >&2
  exit 1
fi
export CLOUDFLARE_ACCOUNT_ID="$ACCOUNT_ID"

# Kiểm chỉ-đọc: liệt kê dự án Pages của đúng tài khoản; phải thấy dự án cũ, và mọi tên miền gắn ở một trong hai dự án.
list=$(npx wrangler pages project list 2>&1) || { echo "$list" | tail -5 >&2; echo "Không đọc được dự án Pages (sai tài khoản/hết quyền?)." >&2; exit 1; }
row=$(grep -E "(^|[│ ])$PROJECT([│ ]|$)" <<<"$list" || true)
[[ -n "$row" ]] || { echo "Không thấy dự án Pages $PROJECT trong tài khoản $ACCOUNT_ID." >&2; exit 1; }
row_moi=$(grep -E "(^|[│ ])$PROJECT_MOI([│ ]|$)" <<<"$list" || true)
for d in "${DOMAINS[@]}"; do
  grep -qF -- "$d" <<<"$row"$'\n'"$row_moi" || { echo "Dự án $PROJECT, $PROJECT_MOI chưa gắn tên miền $d - gắn trước khi deploy (phiếu TMD1)." >&2; exit 1; }
done
echo "KIỂM ĐẠT: dự án $PROJECT, tên miền: ${DOMAINS[*]}; dự án mới $PROJECT_MOI: $([[ -n "$row_moi" ]] && echo "đã có" || echo "chưa có")"
[[ "${1:-}" == "--kiem" ]] && exit 0

npm run build
npx wrangler pages deploy dist --project-name "$PROJECT" --branch main --commit-dirty=true
# Dự án đang phục vụ người dùng xong trước; dự án mới lỗi thì job đỏ nhưng website không bị ảnh hưởng. Tên miền đã chuyển hết thì bỏ dòng
# deploy dự án cũ ở trên TRƯỚC khi đưa _redirects lên đó (HD-0062 mục 4).
[[ -n "$row_moi" ]] || npx wrangler pages project create "$PROJECT_MOI" --production-branch main
npx wrangler pages deploy dist --project-name "$PROJECT_MOI" --branch main --commit-dirty=true
