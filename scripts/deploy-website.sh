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
PROJECT=tsumind-tramon
# Dự án Pages trước 24/12/2026, không còn tên miền nào, chỉ còn chuyển hướng 301 (HD-0062, ADR-0029). KHÔNG BAO GIỜ xoá: tên *.pages.dev
# là toàn cầu, xoá là nhả cho người khác chiếm.
PROJECT_CU=tsudev-trafficmonitor                # TMNC-EXCEPTION: giữ vĩnh viễn (ADR-0029 mục 5.2)
DOMAINS=(tramon.tsumind.com tramon.tsudev.com trafficmonitor.tsudev.com)  # TMNC-EXCEPTION: hai tên cũ 301 sang tên mới; trafficmonitor.tsudev.com không gỡ (website/src/lib/chuyen-huong.mjs)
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

# Kiểm chỉ-đọc: liệt kê dự án Pages của đúng tài khoản; dự án phải có và gắn đủ tên miền.
list=$(npx wrangler pages project list 2>&1) || { echo "$list" | tail -5 >&2; echo "Không đọc được dự án Pages (sai tài khoản/hết quyền?)." >&2; exit 1; }
row=$(grep -E "(^|[│ ])$PROJECT([│ ]|$)" <<<"$list" || true)
[[ -n "$row" ]] || { echo "Không thấy dự án Pages $PROJECT trong tài khoản $ACCOUNT_ID." >&2; exit 1; }
for d in "${DOMAINS[@]}"; do
  grep -qF -- "$d" <<<"$row" || { echo "Dự án $PROJECT chưa gắn tên miền $d - gắn trước khi deploy." >&2; exit 1; }
done
grep -qE "(^|[│ ])$PROJECT_CU([│ ]|$)" <<<"$list" || { echo "Không thấy dự án Pages cũ $PROJECT_CU: có thể đã bị xoá, tên *.pages.dev có nguy cơ bị chiếm - báo chủ dự án." >&2; exit 1; }
echo "KIỂM ĐẠT: dự án $PROJECT, tên miền: ${DOMAINS[*]}; dự án cũ $PROJECT_CU còn giữ"
[[ "${1:-}" == "--kiem" ]] && exit 0

npm run build
npx wrangler pages deploy dist --project-name "$PROJECT" --branch main --commit-dirty=true
# Chạy trong thư mục riêng: đứng ở website/ thì wrangler đẩy kèm website/functions, và đường nào có function thì _redirects không áp dụng.
cd pages-du-an-cu
npx wrangler pages deploy . --project-name "$PROJECT_CU" --branch main --commit-dirty=true
