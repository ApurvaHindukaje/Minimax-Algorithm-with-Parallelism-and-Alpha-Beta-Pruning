
#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <chrono>
#include <omp.h>
using namespace std;

// Utility
int random_first_player() { return rand() % 2; }

// ===================== TIC TAC TOE =====================
class TicTacToe {
	char board[3][3];
public:
	TicTacToe() { memset(board, ' ', sizeof(board)); }
	void print_board() {
		cout << "\n";
		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < 3; ++j) {
				cout << (j ? "|" : "") << board[i][j];
			}
			cout << "\n";
			if (i < 2) cout << "-+-+-\n";
		}
	}
	bool is_moves_left() {
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j)
				if (board[i][j] == ' ') return true;
		return false;
	}
	int evaluate() {
		for (int row = 0; row < 3; ++row)
			if (board[row][0] == board[row][1] && board[row][1] == board[row][2])
				if (board[row][0] == 'O') return +10;
				else if (board[row][0] == 'X') return -10;
		for (int col = 0; col < 3; ++col)
			if (board[0][col] == board[1][col] && board[1][col] == board[2][col])
				if (board[0][col] == 'O') return +10;
				else if (board[0][col] == 'X') return -10;
		if (board[0][0] == board[1][1] && board[1][1] == board[2][2])
			if (board[0][0] == 'O') return +10;
			else if (board[0][0] == 'X') return -10;
		if (board[0][2] == board[1][1] && board[1][1] == board[2][0])
			if (board[0][2] == 'O') return +10;
			else if (board[0][2] == 'X') return -10;
		return 0;
	}
	int minimax(int depth, bool isMax, int alpha, int beta) {
		int score = evaluate();
		if (score == 10 || score == -10) return score;
		if (!is_moves_left()) return 0;
		if (isMax) {
			int best = -1000;
			for (int i = 0; i < 3; ++i) {
				for (int j = 0; j < 3; ++j) {
					if (board[i][j] == ' ') {
						board[i][j] = 'O';
						int val = minimax(depth + 1, !isMax, alpha, beta);
						best = max(best, val);
						alpha = max(alpha, best);
						board[i][j] = ' ';
						if (beta <= alpha) return best;
					}
				}
			}
			return best;
		} else {
			int best = 1000;
			for (int i = 0; i < 3; ++i) {
				for (int j = 0; j < 3; ++j) {
					if (board[i][j] == ' ') {
						board[i][j] = 'X';
						int val = minimax(depth + 1, !isMax, alpha, beta);
						best = min(best, val);
						beta = min(beta, best);
						board[i][j] = ' ';
						if (beta <= alpha) return best;
					}
				}
			}
			return best;
		}
	}
	void best_move(int &row, int &col) {
		int bestVal = -1000;
		row = -1; col = -1;
#pragma omp parallel for collapse(2)
		for (int i = 0; i < 3; ++i) {
			for (int j = 0; j < 3; ++j) {
				if (board[i][j] == ' ') {
					board[i][j] = 'O';
					int moveVal = minimax(0, false, -1000, 1000);
					board[i][j] = ' ';
#pragma omp critical
					{
						if (moveVal > bestVal) {
							bestVal = moveVal;
							row = i; col = j;
						}
					}
				}
			}
		}
	}
	void play() {
		memset(board, ' ', sizeof(board));
		int turn = random_first_player();
		cout << "\nTicTacToe: You are X, AI is O.\n";
		while (true) {
			print_board();
			if (evaluate() == 10) { cout << "AI wins!\n"; break; }
			if (evaluate() == -10) { cout << "You win!\n"; break; }
			if (!is_moves_left()) { cout << "Draw!\n"; break; }
			if (turn == 0) {
				int r, c;
				while (true) {
					cout << "Enter row and col (0-based): ";
					cin >> r >> c;
					if (r >= 0 && r < 3 && c >= 0 && c < 3 && board[r][c] == ' ') break;
					cout << "Invalid! Try again.\n";
				}
				board[r][c] = 'X';
			} else {
                int r, c;
                auto start = std::chrono::high_resolution_clock::now();
                best_move(r, c);
                auto end = std::chrono::high_resolution_clock::now();
                board[r][c] = 'O';
                std::chrono::duration<double, std::milli> duration = end - start;
                cout << "AI played: " << r << ", " << c << " (Time: " << duration.count() << " ms)\n";
			}
			turn = 1 - turn;
		}
	}
};

// ===================== CONNECT FOUR =====================
class ConnectFour {
	char board[6][7];
	int max_depth = 6;
public:
	ConnectFour() { memset(board, ' ', sizeof(board)); }
	void print_board() {
		cout << "\n";
		for (int i = 0; i < 6; ++i) {
			for (int j = 0; j < 7; ++j) cout << (j ? "|" : "") << board[i][j];
			cout << "\n";
		}
		cout << "0 1 2 3 4 5 6\n";
	}
	bool is_moves_left() {
		for (int j = 0; j < 7; ++j) if (board[0][j] == ' ') return true;
		return false;
	}
	bool drop_piece(int col, char piece) {
		for (int i = 5; i >= 0; --i) {
			if (board[i][col] == ' ') { board[i][col] = piece; return true; }
		}
		return false;
	}
	void undo_piece(int col) {
		for (int i = 0; i < 6; ++i) {
			if (board[i][col] != ' ') { board[i][col] = ' '; break; }
		}
	}
	int evaluate() {
		// Simple evaluation: +1000 for win, -1000 for loss, else count 2/3 in a row
		// Check win
		for (int i = 0; i < 6; ++i) for (int j = 0; j < 7; ++j) {
			char p = board[i][j];
			if (p == ' ') continue;
			// Horizontal
			if (j <= 3 && p == board[i][j+1] && p == board[i][j+2] && p == board[i][j+3]) return (p == 'O' ? 1000 : -1000);
			// Vertical
			if (i <= 2 && p == board[i+1][j] && p == board[i+2][j] && p == board[i+3][j]) return (p == 'O' ? 1000 : -1000);
			// Diagonal /
			if (i >= 3 && j <= 3 && p == board[i-1][j+1] && p == board[i-2][j+2] && p == board[i-3][j+3]) return (p == 'O' ? 1000 : -1000);
			// Diagonal \
			if (i <= 2 && j <= 3 && p == board[i+1][j+1] && p == board[i+2][j+2] && p == board[i+3][j+3]) return (p == 'O' ? 1000 : -1000);
		}
		return 0;
	}
	int minimax(int depth, bool isMax, int alpha, int beta) {
		int score = evaluate();
		if (score == 1000 || score == -1000 || depth == max_depth || !is_moves_left()) return score;
		if (isMax) {
			int best = -10000;
			for (int j = 0; j < 7; ++j) {
				if (board[0][j] == ' ') {
					drop_piece(j, 'O');
					int val = minimax(depth + 1, false, alpha, beta);
					best = max(best, val);
					alpha = max(alpha, best);
					undo_piece(j);
					if (beta <= alpha) break;
				}
			}
			return best;
		} else {
			int best = 10000;
			for (int j = 0; j < 7; ++j) {
				if (board[0][j] == ' ') {
					drop_piece(j, 'X');
					int val = minimax(depth + 1, true, alpha, beta);
					best = min(best, val);
					beta = min(beta, best);
					undo_piece(j);
					if (beta <= alpha) break;
				}
			}
			return best;
		}
	}
	void best_move(int &col) {
		int bestVal = -10000;
		col = -1;
#pragma omp parallel for
		for (int j = 0; j < 7; ++j) {
			if (board[0][j] == ' ') {
				drop_piece(j, 'O');
				int moveVal = minimax(0, false, -10000, 10000);
				undo_piece(j);
#pragma omp critical
				{
					if (moveVal > bestVal) {
						bestVal = moveVal;
						col = j;
					}
				}
			}
		}
	}
	void play() {
		memset(board, ' ', sizeof(board));
		int turn = random_first_player();
		cout << "\nConnect Four: You are X, AI is O.\n";
		while (true) {
			print_board();
			int eval = evaluate();
			if (eval == 1000) { cout << "AI wins!\n"; break; }
			if (eval == -1000) { cout << "You win!\n"; break; }
			if (!is_moves_left()) { cout << "Draw!\n"; break; }
			if (turn == 0) {
				int c;
				while (true) {
					cout << "Enter column (0-6): ";
					cin >> c;
					if (c >= 0 && c < 7 && board[0][c] == ' ') break;
					cout << "Invalid! Try again.\n";
				}
				drop_piece(c, 'X');
			} else {
                int c;
                auto start = std::chrono::high_resolution_clock::now();
                best_move(c);
                auto end = std::chrono::high_resolution_clock::now();
                drop_piece(c, 'O');
                std::chrono::duration<double, std::milli> duration = end - start;
                cout << "AI played: " << c << " (Time: " << duration.count() << " ms)\n";
			}
			turn = 1 - turn;
		}
	}
};

// ===================== OTHELLO (REVERSI) =====================
class Othello {
	char board[8][8];
	int max_depth = 5;
	const int dx[8] = {-1,-1,-1,0,1,1,1,0};
	const int dy[8] = {-1,0,1,1,1,0,-1,-1};
public:
	Othello() { memset(board, ' ', sizeof(board)); }
	void init_board() {
		memset(board, ' ', sizeof(board));
		board[3][3] = board[4][4] = 'O';
		board[3][4] = board[4][3] = 'X';
	}
	void print_board() {
		cout << "\n  0 1 2 3 4 5 6 7\n";
		for (int i = 0; i < 8; ++i) {
			cout << i << " ";
			for (int j = 0; j < 8; ++j) cout << board[i][j] << ' ';
			cout << "\n";
		}
	}
	bool on_board(int x, int y) { return x >= 0 && x < 8 && y >= 0 && y < 8; }
	bool valid_move(int x, int y, char player) {
		if (board[x][y] != ' ') return false;
		char opp = (player == 'X' ? 'O' : 'X');
		for (int d = 0; d < 8; ++d) {
			int nx = x + dx[d], ny = y + dy[d], cnt = 0;
			while (on_board(nx, ny) && board[nx][ny] == opp) {
				nx += dx[d]; ny += dy[d]; cnt++;
			}
			if (cnt && on_board(nx, ny) && board[nx][ny] == player) return true;
		}
		return false;
	}
	vector<pair<int,int>> get_moves(char player) {
		vector<pair<int,int>> moves;
		for (int i = 0; i < 8; ++i)
			for (int j = 0; j < 8; ++j)
				if (valid_move(i, j, player)) moves.emplace_back(i, j);
		return moves;
	}
	void make_move(int x, int y, char player) {
		board[x][y] = player;
		char opp = (player == 'X' ? 'O' : 'X');
		for (int d = 0; d < 8; ++d) {
			int nx = x + dx[d], ny = y + dy[d], cnt = 0;
			while (on_board(nx, ny) && board[nx][ny] == opp) {
				nx += dx[d]; ny += dy[d]; cnt++;
			}
			if (cnt && on_board(nx, ny) && board[nx][ny] == player) {
				nx = x + dx[d]; ny = y + dy[d];
				while (on_board(nx, ny) && board[nx][ny] == opp) {
					board[nx][ny] = player;
					nx += dx[d]; ny += dy[d];
				}
			}
		}
	}
	int evaluate() {
		int cntO = 0, cntX = 0;
		for (int i = 0; i < 8; ++i)
			for (int j = 0; j < 8; ++j)
				if (board[i][j] == 'O') cntO++;
				else if (board[i][j] == 'X') cntX++;
		return cntO - cntX;
	}
	int minimax(int depth, bool isMax, int alpha, int beta) {
		char player = isMax ? 'O' : 'X';
		vector<pair<int,int>> moves = get_moves(player);
		if (depth == max_depth || moves.empty()) return evaluate();
		if (isMax) {
			int best = -10000;
			for (auto &m : moves) {
				char tmp[8][8]; memcpy(tmp, board, sizeof(board));
				make_move(m.first, m.second, player);
				int val = minimax(depth + 1, false, alpha, beta);
				memcpy(board, tmp, sizeof(board));
				best = max(best, val);
				alpha = max(alpha, best);
				if (beta <= alpha) break;
			}
			return best;
		} else {
			int best = 10000;
			for (auto &m : moves) {
				char tmp[8][8]; memcpy(tmp, board, sizeof(board));
				make_move(m.first, m.second, player);
				int val = minimax(depth + 1, true, alpha, beta);
				memcpy(board, tmp, sizeof(board));
				best = min(best, val);
				beta = min(beta, best);
				if (beta <= alpha) break;
			}
			return best;
		}
	}
	void best_move(int &x, int &y) {
		int bestVal = -10000;
		x = y = -1;
		vector<pair<int,int>> moves = get_moves('O');
#pragma omp parallel for
		for (int i = 0; i < (int)moves.size(); ++i) {
			auto m = moves[i];
			char tmp[8][8]; memcpy(tmp, board, sizeof(board));
			make_move(m.first, m.second, 'O');
			int moveVal = minimax(0, false, -10000, 10000);
			memcpy(board, tmp, sizeof(board));
#pragma omp critical
			{
				if (moveVal > bestVal) {
					bestVal = moveVal;
					x = m.first; y = m.second;
				}
			}
		}
	}
	void play() {
		init_board();
		int turn = random_first_player();
		cout << "\nOthello: You are X, AI is O.\n";
		while (true) {
			print_board();
			vector<pair<int,int>> moves = get_moves(turn == 0 ? 'X' : 'O');
			if (moves.empty()) {
				if (get_moves(turn == 1 ? 'X' : 'O').empty()) break;
				cout << (turn == 0 ? "You" : "AI") << " has no moves, skipping.\n";
				turn = 1 - turn;
				continue;
			}
			if (turn == 0) {
				int x, y;
				while (true) {
					cout << "Enter row and col (0-7): ";
					cin >> x >> y;
					if (valid_move(x, y, 'X')) break;
					cout << "Invalid! Try again.\n";
				}
				make_move(x, y, 'X');
			} else {
                int x, y;
                auto start = std::chrono::high_resolution_clock::now();
                best_move(x, y);
                auto end = std::chrono::high_resolution_clock::now();
                make_move(x, y, 'O');
                std::chrono::duration<double, std::milli> duration = end - start;
                cout << "AI played: " << x << ", " << y << " (Time: " << duration.count() << " ms)\n";
			}
			turn = 1 - turn;
		}
		int score = evaluate();
		if (score > 0) cout << "AI wins!\n";
		else if (score < 0) cout << "You win!\n";
		else cout << "Draw!\n";
	}
};

// ===================== CHECKERS (Simplified) =====================
class Checkers {
	char board[8][8];
	int max_depth = 6;
public:
	Checkers() { memset(board, ' ', sizeof(board)); }
	void init_board() {
		memset(board, ' ', sizeof(board));
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 8; ++j)
				if ((i + j) % 2 == 1) board[i][j] = 'O';
		for (int i = 5; i < 8; ++i)
			for (int j = 0; j < 8; ++j)
				if ((i + j) % 2 == 1) board[i][j] = 'X';
	}
	void print_board() {
		cout << "\n  0 1 2 3 4 5 6 7\n";
		for (int i = 0; i < 8; ++i) {
			cout << i << " ";
			for (int j = 0; j < 8; ++j) cout << board[i][j] << ' ';
			cout << "\n";
		}
	}
	struct Move { int sx, sy, dx, dy, capx, capy; };
	vector<Move> get_moves(char player) {
		vector<Move> moves;
		int dir = (player == 'X' ? -1 : 1);
		char opp = (player == 'X' ? 'O' : 'X');
		for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
			if (board[i][j] != player) continue;
			int ni = i + dir, nj1 = j - 1, nj2 = j + 1;
			if (ni >= 0 && ni < 8) {
				if (nj1 >= 0 && board[ni][nj1] == ' ') moves.push_back({i, j, ni, nj1, -1, -1});
				if (nj2 < 8 && board[ni][nj2] == ' ') moves.push_back({i, j, ni, nj2, -1, -1});
			}
			// Capture
			int ci1 = i + 2*dir, cj1 = j - 2, mi1 = i + dir, mj1 = j - 1;
			if (ci1 >= 0 && ci1 < 8 && cj1 >= 0 && board[ci1][cj1] == ' ' && board[mi1][mj1] == opp)
				moves.push_back({i, j, ci1, cj1, mi1, mj1});
			int ci2 = i + 2*dir, cj2 = j + 2, mi2 = i + dir, mj2 = j + 1;
			if (ci2 >= 0 && ci2 < 8 && cj2 < 8 && board[ci2][cj2] == ' ' && board[mi2][mj2] == opp)
				moves.push_back({i, j, ci2, cj2, mi2, mj2});
		}
		return moves;
	}
	void make_move(const Move &m) {
		board[m.dx][m.dy] = board[m.sx][m.sy];
		board[m.sx][m.sy] = ' ';
		if (m.capx != -1) board[m.capx][m.capy] = ' ';
	}
	void undo_move(const Move &m, char captured) {
		board[m.sx][m.sy] = board[m.dx][m.dy];
		board[m.dx][m.dy] = ' ';
		if (m.capx != -1) board[m.capx][m.capy] = captured;
	}
	int evaluate() {
		int cntO = 0, cntX = 0;
		for (int i = 0; i < 8; ++i)
			for (int j = 0; j < 8; ++j)
				if (board[i][j] == 'O') cntO++;
				else if (board[i][j] == 'X') cntX++;
		return cntO - cntX;
	}
	int minimax(int depth, bool isMax, int alpha, int beta) {
		char player = isMax ? 'O' : 'X';
		vector<Move> moves = get_moves(player);
		if (depth == max_depth || moves.empty()) return evaluate();
		if (isMax) {
			int best = -10000;
			for (auto &m : moves) {
				char captured = (m.capx != -1) ? board[m.capx][m.capy] : ' ';
				make_move(m);
				int val = minimax(depth + 1, false, alpha, beta);
				undo_move(m, captured);
				best = max(best, val);
				alpha = max(alpha, best);
				if (beta <= alpha) break;
			}
			return best;
		} else {
			int best = 10000;
			for (auto &m : moves) {
				char captured = (m.capx != -1) ? board[m.capx][m.capy] : ' ';
				make_move(m);
				int val = minimax(depth + 1, true, alpha, beta);
				undo_move(m, captured);
				best = min(best, val);
				beta = min(beta, best);
				if (beta <= alpha) break;
			}
			return best;
		}
	}
	void best_move(Move &bestm) {
		int bestVal = -10000;
		vector<Move> moves = get_moves('O');
#pragma omp parallel for
		for (int i = 0; i < (int)moves.size(); ++i) {
			auto m = moves[i];
			char captured = (m.capx != -1) ? board[m.capx][m.capy] : ' ';
			make_move(m);
			int moveVal = minimax(0, false, -10000, 10000);
			undo_move(m, captured);
#pragma omp critical
			{
				if (moveVal > bestVal) {
					bestVal = moveVal;
					bestm = m;
				}
			}
		}
	}
	void play() {
		init_board();
		int turn = random_first_player();
		cout << "\nCheckers: You are X, AI is O.\n";
		while (true) {
			print_board();
			vector<Move> moves = get_moves(turn == 0 ? 'X' : 'O');
			if (moves.empty()) break;
			if (turn == 0) {
				int sx, sy, dx, dy;
				while (true) {
					cout << "Enter move (from_x from_y to_x to_y): ";
					cin >> sx >> sy >> dx >> dy;
					bool found = false;
					for (auto &m : moves) if (m.sx == sx && m.sy == sy && m.dx == dx && m.dy == dy) { found = true; break; }
					if (found) break;
					cout << "Invalid! Try again.\n";
				}
				for (auto &m : moves) if (m.sx == sx && m.sy == sy && m.dx == dx && m.dy == dy) { make_move(m); break; }
			} else {
                Move bm;
                auto start = std::chrono::high_resolution_clock::now();
                best_move(bm);
                auto end = std::chrono::high_resolution_clock::now();
                make_move(bm);
                std::chrono::duration<double, std::milli> duration = end - start;
                cout << "AI played: (" << bm.sx << "," << bm.sy << ") -> (" << bm.dx << "," << bm.dy << ") (Time: " << duration.count() << " ms)\n";
			}
			turn = 1 - turn;
		}
		int score = evaluate();
		if (score > 0) cout << "AI wins!\n";
		else if (score < 0) cout << "You win!\n";
		else cout << "Draw!\n";
	}
};

// ===================== CHESS (Simplified) =====================
class Chess {
	char board[8][8];
	int max_depth = 4;
public:
	Chess() { memset(board, ' ', sizeof(board)); }
	void init_board() {
		const char *init[8] = {
			"rnbqkbnr",
			"pppppppp",
			"        ",
			"        ",
			"        ",
			"        ",
			"PPPPPPPP",
			"RNBQKBNR"
		};
		for (int i = 0; i < 8; ++i)
			for (int j = 0; j < 8; ++j)
				board[i][j] = init[i][j];
	}
	void print_board() {
		cout << "\n  0 1 2 3 4 5 6 7\n";
		for (int i = 0; i < 8; ++i) {
			cout << i << " ";
			for (int j = 0; j < 8; ++j) cout << board[i][j] << ' ';
			cout << "\n";
		}
	}
	struct Move { int sx, sy, dx, dy; char captured; };
	bool is_white(char p) { return p >= 'A' && p <= 'Z'; }
	bool is_black(char p) { return p >= 'a' && p <= 'z'; }
	bool is_empty(int x, int y) { return board[x][y] == ' '; }
	vector<Move> get_moves(bool white) {
		vector<Move> moves;
		for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
			char p = board[i][j];
			if (p == ' ' || (white && !is_white(p)) || (!white && !is_black(p))) continue;
			int dir = white ? -1 : 1;
			if (p == 'P' || p == 'p') {
				int ni = i + dir;
				if (ni >= 0 && ni < 8) {
					if (is_empty(ni, j)) moves.push_back({i, j, ni, j, ' '});
					if (j > 0 && ((white && is_black(board[ni][j-1])) || (!white && is_white(board[ni][j-1]))))
						moves.push_back({i, j, ni, j-1, board[ni][j-1]});
					if (j < 7 && ((white && is_black(board[ni][j+1])) || (!white && is_white(board[ni][j+1]))))
						moves.push_back({i, j, ni, j+1, board[ni][j+1]});
				}
			} else if (p == 'N' || p == 'n') {
				int dx[] = {-2,-2,-1,-1,1,1,2,2}, dy[] = {-1,1,-2,2,-2,2,-1,1};
				for (int d = 0; d < 8; ++d) {
					int ni = i + dx[d], nj = j + dy[d];
					if (ni >= 0 && ni < 8 && nj >= 0 && nj < 8 && (is_empty(ni, nj) || (white && is_black(board[ni][nj])) || (!white && is_white(board[ni][nj]))))
						moves.push_back({i, j, ni, nj, board[ni][nj]});
				}
			} else if (p == 'B' || p == 'b' || p == 'R' || p == 'r' || p == 'Q' || p == 'q') {
				int dirs[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};
				int start = 0, end = 8;
				if (p == 'B' || p == 'b') { start = 4; }
				if (p == 'R' || p == 'r') { end = 4; }
				for (int d = start; d < end; ++d) {
					int ni = i + dirs[d][0], nj = j + dirs[d][1];
					while (ni >= 0 && ni < 8 && nj >= 0 && nj < 8) {
						if (is_empty(ni, nj)) moves.push_back({i, j, ni, nj, ' '});
						else {
							if ((white && is_black(board[ni][nj])) || (!white && is_white(board[ni][nj])))
								moves.push_back({i, j, ni, nj, board[ni][nj]});
							break;
						}
						ni += dirs[d][0]; nj += dirs[d][1];
					}
				}
			} else if (p == 'K' || p == 'k') {
				for (int dx = -1; dx <= 1; ++dx) for (int dy = -1; dy <= 1; ++dy) {
					if (dx == 0 && dy == 0) continue;
					int ni = i + dx, nj = j + dy;
					if (ni >= 0 && ni < 8 && nj >= 0 && nj < 8 && (is_empty(ni, nj) || (white && is_black(board[ni][nj])) || (!white && is_white(board[ni][nj]))))
						moves.push_back({i, j, ni, nj, board[ni][nj]});
				}
			}
		}
		return moves;
	}
	void make_move(const Move &m) {
		board[m.dx][m.dy] = board[m.sx][m.sy];
		board[m.sx][m.sy] = ' ';
	}
	void undo_move(const Move &m) {
		board[m.sx][m.sy] = board[m.dx][m.dy];
		board[m.dx][m.dy] = m.captured;
	}
	int piece_value(char p) {
		switch (tolower(p)) {
			case 'p': return 1;
			case 'n': case 'b': return 3;
			case 'r': return 5;
			case 'q': return 9;
			case 'k': return 100;
			default: return 0;
		}
	}
	int evaluate() {
		int score = 0;
		for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
			char p = board[i][j];
			if (p == ' ') continue;
			int val = piece_value(p);
			if (is_white(p)) score += val;
			else score -= val;
		}
		return score;
	}
	bool king_captured(bool white) {
		char k = white ? 'K' : 'k';
		for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) if (board[i][j] == k) return false;
		return true;
	}
	int minimax(int depth, bool white, int alpha, int beta) {
		if (king_captured(!white)) return white ? 10000 : -10000;
		if (depth == max_depth) return evaluate();
		vector<Move> moves = get_moves(white);
		if (moves.empty()) return evaluate();
		if (white) {
			int best = -10000;
			for (auto &m : moves) {
				make_move(m);
				int val = minimax(depth + 1, false, alpha, beta);
				undo_move(m);
				best = max(best, val);
				alpha = max(alpha, best);
				if (beta <= alpha) break;
			}
			return best;
		} else {
			int best = 10000;
			for (auto &m : moves) {
				make_move(m);
				int val = minimax(depth + 1, true, alpha, beta);
				undo_move(m);
				best = min(best, val);
				beta = min(beta, best);
				if (beta <= alpha) break;
			}
			return best;
		}
	}
	void best_move(Move &bestm, bool white) {
		int bestVal = white ? -10000 : 10000;
		vector<Move> moves = get_moves(white);
#pragma omp parallel for
		for (int i = 0; i < (int)moves.size(); ++i) {
			auto m = moves[i];
			make_move(m);
			int moveVal = minimax(1, !white, -10000, 10000);
			undo_move(m);
#pragma omp critical
			{
				if (white && moveVal > bestVal) { bestVal = moveVal; bestm = m; }
				if (!white && moveVal < bestVal) { bestVal = moveVal; bestm = m; }
			}
		}
	}
	void play() {
		init_board();
		int turn = random_first_player();
		cout << "\nChess: You are White (uppercase), AI is Black (lowercase).\n";
		while (true) {
			print_board();
			if (king_captured(false)) { cout << "You win!\n"; break; }
			if (king_captured(true)) { cout << "AI wins!\n"; break; }
			vector<Move> moves = get_moves(turn == 0);
			if (moves.empty()) { cout << (turn == 0 ? "You" : "AI") << " has no moves. Draw!\n"; break; }
			if (turn == 0) {
				int sx, sy, dx, dy;
				while (true) {
					cout << "Enter move (from_x from_y to_x to_y): ";
					cin >> sx >> sy >> dx >> dy;
					bool found = false;
					for (auto &m : moves) if (m.sx == sx && m.sy == sy && m.dx == dx && m.dy == dy) { found = true; break; }
					if (found) break;
					cout << "Invalid! Try again.\n";
				}
				for (auto &m : moves) if (m.sx == sx && m.sy == sy && m.dx == dx && m.dy == dy) { make_move(m); break; }
			} else {
                Move bm;
                auto start = std::chrono::high_resolution_clock::now();
                best_move(bm, false);
                auto end = std::chrono::high_resolution_clock::now();
                make_move(bm);
                std::chrono::duration<double, std::milli> duration = end - start;
                cout << "AI played: (" << bm.sx << "," << bm.sy << ") -> (" << bm.dx << "," << bm.dy << ") (Time: " << duration.count() << " ms)\n";
			}
			turn = 1 - turn;
		}
	}
};

// ===================== MAIN MENU =====================
int main() {
	srand((unsigned)time(0));
	cout << "\n==== Board Games AI Project ====" << endl;
	while (true) {
		cout << "\nSelect a game to play:\n";
		cout << "1. Checkers\n2. Othello (Reversi)\n3. Connect Four\n4. Chess\n5. TicTacToe\n0. Exit\nChoice: ";
		int ch; cin >> ch;
		if (ch == 0) break;
		if (ch == 1) { Checkers g; g.play(); }
		else if (ch == 2) { Othello g; g.play(); }
		else if (ch == 3) { ConnectFour g; g.play(); }
		else if (ch == 4) { Chess g; g.play(); }
		else if (ch == 5) { TicTacToe g; g.play(); }
		else cout << "Invalid!\n";
	}
	cout << "Goodbye!\n";
	return 0;
}
