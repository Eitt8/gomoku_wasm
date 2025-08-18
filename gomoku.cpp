// gomoku.cpp — Web(WASM) 用。JS から gv_* を呼び出して使う。
// 評価関数: .OO. と .OOO.（両端空き2/3連の端）を強く評価して .OOOO. になる前に塞ぐ。

#include <vector>
#include <utility>
#include <algorithm>
#include <limits>
#include <emscripten/emscripten.h>

using namespace std;

#define rep(i, n) for (int i = 0; i < (int)(n); i++)
#define rep2(i, s, n) for (int i = (s); i < (int)(n); i++)
#define repm(i, a, b) for (int i = (a); i > (int)(b); i--)

static const int N = 15;

vector<vector<char>> board(N, vector<char>(N, '.'));
vector<vector<int>>  number(N, vector<int>(N, 0)); // ヒートマップ

vector<pair<int,int>> directions = {
    {0,1},  // 縦
    {1,0},  // 横
    {1,1},  // 右下
    {1,-1}, // 左下
};

inline bool inBounds(int x, int y) {
    return 0 <= x && x < N && 0 <= y && y < N;
}

bool isFull() {
    rep(i, N) rep(j, N) if (board[i][j] == '.') return false;
    return true;
}

// ===== あなた提示の勝利判定 =====
bool check(int x, int y, char player) {
    for (auto [dx, dy] : directions) {
        int count = 1;
        for (int i = 1; i < 5; i++) {
            int nx = x + dx * i, ny = y + dy * i;
            if (inBounds(nx, ny) && board[nx][ny] == player) count++;
            else break;
        }
        for (int i = 1; i < 5; i++) {
            int nx = x - dx * i, ny = y - dy * i;
            if (inBounds(nx, ny) && board[nx][ny] == player) count++;
            else break;
        }
        if (count >= 5) return true;
    }
    return false;
}

// ===== あなた提示の評価関数（.OO. / .OOO. を強化） =====
int evaluationfunc(int x, int y, char /*player*/) {

    int score = 0; // スコア、最後に返す
    for (auto [dx, dy] : directions) {
        int my_count = 0;     // AI('x') のカウント（片側で敵に当たるまで）
        int empty_count = 0;  // '.' のカウント（片側で敵に当たるまで）
        int enemy_count = 0;  // 'o' のカウント（両側合算）
        int block_count = 0;  // 端にぶつかった回数（片側）
        bool enemytouched = false; // 敵にぶつかったか？
        bool opentwoenddot   = false; // ". O O ." の端か
        bool openthreeenddot = false; // ". O O O ." の端か

        // 正方向
        for (int i = 1; i < 5; i++) {
            int nx = x + dx * i;
            int ny = y + dy * i;

            // i==1 のときだけ .OO. と .OOO. を先読みチェック
            if (i == 1) {
                int nx2 = x + 2*dx, ny2 = y + 2*dy;
                int nx3 = x + 3*dx, ny3 = y + 3*dy;
                if (inBounds(nx,ny) && inBounds(nx2,ny2) && inBounds(nx3,ny3) &&
                    board[nx][ny]  == 'o' &&
                    board[nx2][ny2] == 'o' &&
                    board[nx3][ny3] == '.') {
                    opentwoenddot = true; // . O O .
                }
                int nx4 = x + 4*dx, ny4 = y + 4*dy;
                if (inBounds(nx,ny) && inBounds(nx2,ny2) && inBounds(nx3,ny3) && inBounds(nx4,ny4) &&
                    board[nx][ny]  == 'o' &&
                    board[nx2][ny2] == 'o' &&
                    board[nx3][ny3] == 'o' &&
                    board[nx4][ny4] == '.') {
                    openthreeenddot = true; // . O O O .
                }
            }

            if (inBounds(nx,ny))  {
                if (board[nx][ny] == 'o') { // player('o') のカウント
                    enemy_count++;
                    if (!enemytouched) block_count++;
                    enemytouched = true;
                }
                else if (board[nx][ny] == '.') { // '.' のカウント
                    if (!enemytouched) empty_count++;
                }
                else { // 'x' のカウント
                    if (!enemytouched) my_count++;
                }
            } else {
                if (!enemytouched) block_count++;
                break;
            }
        }

        // 逆方向
        enemytouched = false;
        for (int i = 1; i < 5; i++) {
            int nx = x - dx * i;
            int ny = y - dy * i;

            // i==1 のときだけ .OO. と .OOO. を先読みチェック
            if (i == 1) {
                int nx2 = x - 2*dx, ny2 = y - 2*dy;
                int nx3 = x - 3*dx, ny3 = y - 3*dy;
                if (inBounds(nx,ny) && inBounds(nx2,ny2) && inBounds(nx3,ny3) &&
                    board[nx][ny]  == 'o' &&
                    board[nx2][ny2] == 'o' &&
                    board[nx3][ny3] == '.') {
                    opentwoenddot = true; // . O O .（逆）
                }
                int nx4 = x - 4*dx, ny4 = y - 4*dy;
                if (inBounds(nx,ny) && inBounds(nx2,ny2) && inBounds(nx3,ny3) && inBounds(nx4,ny4) &&
                    board[nx][ny]  == 'o' &&
                    board[nx2][ny2] == 'o' &&
                    board[nx3][ny3] == 'o' &&
                    board[nx4][ny4] == '.') {
                    openthreeenddot = true; // . O O O .（逆）
                }
            }

            if (inBounds(nx,ny))  {
                if (board[nx][ny] == 'o') {
                    enemy_count++;
                    if (!enemytouched) block_count++;
                    enemytouched = true;
                }
                else if (board[nx][ny] == '.') {
                    if (!enemytouched) empty_count++;
                }
                else { // 'x'
                    if (!enemytouched) my_count++;
                }
            } else {
                if (!enemytouched) block_count++;
                break;
            }
        }

        // 攻撃スコア（自分の連）
        int temp_score = 0;
        if (my_count == 1) temp_score = 10;
        else if (my_count == 2) temp_score = 100;
        else if (my_count == 3) temp_score = 1000;
        else if (my_count >= 4) temp_score = 100000000;

        // 到達不可能なラインは0
        if ((empty_count + my_count + 1) < 5) temp_score = 0;
        else temp_score += 10 * empty_count;

        if (block_count == 0) score += temp_score;
        else if (block_count == 1) score += temp_score / 2;

        // 防御スコア（相手の連）
        int def_score = 0;
        if (enemy_count >= 4)      def_score = 10000000;
        else if (enemy_count == 3) def_score = 1000000;
        else if (enemy_count == 2) def_score = 1000;

        // .OOO. を最優先、ダメなら .OO.
        if (openthreeenddot) def_score = max(def_score, 2000000);
        else if (opentwoenddot) def_score = max(def_score, 200000);

        score += def_score;
    }

    return score;
}

// ===== JS から使う API（従来どおり） =====
extern "C" {

EMSCRIPTEN_KEEPALIVE
int gv_size() { return N; }

EMSCRIPTEN_KEEPALIVE
void gv_reset() {
    rep(i, N) rep(j, N) board[i][j] = '.';
    rep(i, N) rep(j, N) number[i][j] = 0;
}

EMSCRIPTEN_KEEPALIVE
int gv_get_cell(int x, int y) {
    if (!inBounds(x, y)) return -1;
    char c = board[x][y];
    if (c == '.') return 0;
    if (c == 'o') return 1;
    return 2; // 'x'
}

EMSCRIPTEN_KEEPALIVE
void gv_recompute_heat() {
    rep(i, N) rep(j, N) {
        number[i][j] = (board[i][j] == '.') ? evaluationfunc(i, j, 'x') : 0;
    }
}

EMSCRIPTEN_KEEPALIVE
int gv_get_heat(int x, int y) {
    if (!inBounds(x, y)) return 0;
    return number[x][y];
}

// 人（'o'）の着手
// 返り値: 0=続行, 1=人勝ち, 2=引き分け, 負=エラー
EMSCRIPTEN_KEEPALIVE
int gv_player_move(int x, int y) {
    if (!inBounds(x, y)) return -1;
    if (board[x][y] != '.') return -2;
    board[x][y] = 'o';
    if (check(x, y, 'o')) return 1;
    if (isFull()) return 2;
    return 0;
}

// AI（'x'）の着手
// 返り値: 0=続行, 3=AI勝ち, 2=引き分け
EMSCRIPTEN_KEEPALIVE
int gv_ai_move() {
    // 空点収集
    vector<pair<int,int>> empty;
    rep(i, N) rep(j, N) if (board[i][j] == '.') empty.emplace_back(i, j);

    // 1) AI が即勝てる手
    for (auto [i, j] : empty) {
        board[i][j] = 'x';
        if (check(i, j, 'x')) return 3; // 置いたまま勝ち
        board[i][j] = '.';
    }

    // 2) 相手が即勝つ手をブロック
    for (auto [i, j] : empty) {
        board[i][j] = 'o';
        bool opp_wins = check(i, j, 'o');
        board[i][j] = '.';
        if (opp_wins) {
            board[i][j] = 'x';              // 即ブロック
            if (check(i, j, 'x')) return 3; // たまたま勝てたら勝ち
            if (isFull()) return 2;
            return 0;
        }
    }

    // 3) 評価関数でベスト手
    int bestscore = numeric_limits<int>::min();
    int bx = -1, by = -1;
    rep(i, N) rep(j, N) {
        if (board[i][j] != '.') { number[i][j] = 0; continue; }
        int s = evaluationfunc(i, j, 'x');
        number[i][j] = s; // ヒートマップ更新
        if (s > bestscore) { bestscore = s; bx = i; by = j; }
    }

    if (bx >= 0) {
        board[bx][by] = 'x';
        if (check(bx, by, 'x')) return 3;
        if (isFull()) return 2;
        return 0;
    }
    return 2; // 置けない＝引き分け
}

} // extern "C"
