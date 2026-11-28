#include<iostream>
#include <SFML/Graphics.hpp>
#include <optional>
#include<cstdlib>
#include<ctime>
#include<fstream>
#include<string>
using namespace std;
struct game_state {
	int score;
	int moves;
	int combo_multiplier;
};
struct player {
	char name[30];
	int score;
};
void init_board(int board[][9], int size, int level)
{
	for (int i = 0; i < size; i++)
	{
		for (int j = 0; j < size; j++)
		{
			do {
				board[i][j] = rand() % 5;
			} while ((j >= 2 && board[i][j] == board[i][j - 1] && board[i][j] == board[i][j - 2]) ||
				(i >= 2 && board[i][j] == board[i - 1][j] && board[i][j] == board[i - 2][j]));
		}
	}
	int blockers = 2 + (level - 1) * 2;
	if (blockers > 12) blockers = 12;
	int placed = 0;
	while (placed < blockers)
	{
		int r = rand() % size;
		int c = rand() % size;
		if (board[r][c] != 5)
		{
			board[r][c] = 5;
			placed++;
		}
	}
}


void apply_gravity(int board[][9], int size, int special[][9]) {
	for (int col = 0; col < size; col++) {
		int check_free_box = 8;
		for (int row = 8; row >= 0; row--) {
			if (board[row][col] == 5) {
				check_free_box = row - 1;
			}
			else if (board[row][col] != -1) {
				board[check_free_box][col] = board[row][col];
				special[check_free_box][col] = special[row][col];
				if (check_free_box != row) {
					board[row][col] = -1;
					special[row][col] = 0;
				}
				check_free_box--;
			}
		}
	}
}

void refill_board(int board[][9], int size)
{
	for (int row = 0;row < 9;row++)
	{
		for (int col = 0;col < 9;col++)
		{
			if (board[row][col] == -1) {
				board[row][col] = rand() % 5;
			}
		}
	}
}
bool match_in_row(int board[][9], int size, bool matched[][9], int& match_len)
{
	int count = 0;
	bool found = false;
	for (int row = 0;row < 9;row++)
	{
		for (int col = 0;col < 7;col++)
		{
			int current = board[row][col];
			if (current >= 0 && current < 5 && current == board[row][col + 1] && current == board[row][col + 2])
			{
				found = true;
				count = 3;
				matched[row][col] = matched[row][col + 1] = matched[row][col + 2] = true;
				if (col + 3 < size && board[row][col + 3] == board[row][col]) {
					count = 4;
					matched[row][col + 3] = true;
					if (col + 4 < size && board[row][col + 4] == board[row][col])
					{
						count = 5;
						matched[row][col + 4] = true;
					}
				}
				if (count > match_len)
					match_len = count;
				col += count - 1;
			}
		}
	}
	return found;
}
bool match_in_col(int board[][9], int size, bool matched[][9], int& match_len)
{
	int count = 0;
	bool found = false;
	for (int col = 0;col < 9;col++)
	{
		for (int row = 0;row < 7;row++)
		{
			int current = board[row][col];
			if (current >= 0 && current < 5 && current == board[row + 1][col] && current == board[row + 2][col])
			{
				found = true;
				count = 3;
				matched[row][col] = matched[row + 1][col] = matched[row + 2][col] = true;
				if (row + 3 < size && current == board[row + 3][col])
				{
					count = 4;
					matched[row + 3][col] = true;
					if (row + 4 < size && board[row + 4][col] == current)
					{
						count = 5;
						matched[row + 4][col] = true;
					}
				}
				if (count > match_len)
				{
					match_len = count;
				}
				row += count - 1;
			}
		}
	}
	return found;
}
void trigger_special(int board[][9], int size, int special[][9], game_state& state, int row, int col)
{
	int sp = special[row][col];
	int color = board[row][col];
	special[row][col] = 0;
	if (sp == 1)
	{
		for (int i = 0;i < 9;i++)
		{
			board[row][i] = -1;
			special[row][i] = 0;
		}
		state.score += 40;
	}
	else if (sp == 2)
	{
		for (int i = 0;i < 9;i++)
		{
			board[i][col] = -1;
			special[i][col] = 0;
		}
		state.score += 40;
	}
	else if (sp == 3) {
		for (int i = row - 1; i <= row + 1; i++) {
			for (int j = col - 1; j <= col + 1; j++) {
				if (i >= 0 && i < 9 && j >= 0 && j < 9) {
					board[i][j] = -1;
					special[i][j] = 0;
				}
			}
		}
		state.score += 60;
	}
	else if (sp == 4) {
		board[row][col] = -1;
		for (int i = 0; i < 9; i++) {
			for (int j = 0; j < 9; j++) {
				if (board[i][j] == color) {
					board[i][j] = -1;
					special[i][j] = 0;
				}
			}
		}
		state.score += 50;
	}
}
bool crush_matches(int board[][9], int size, int special[][9], game_state& state, int& max_match_len) {
	bool rowMatched[9][9] = { false };
	bool colMatched[9][9] = { false };
	int rowLen = 0, colLen = 0;

	bool rowFound = match_in_row(board, size, rowMatched, rowLen);
	bool colFound = match_in_col(board, size, colMatched, colLen);

	max_match_len = (rowLen > colLen) ? rowLen : colLen;

	if (rowFound || colFound) {
		int spawn_r = -1, spawn_c = -1, spawn_type = 0, spawn_color = -1;

		for (int r = 0; r < size; r++) {
			for (int c = 0; c < size; c++) {
				if (rowMatched[r][c] && colMatched[r][c]) {
					spawn_r = r;
					spawn_c = c;
					spawn_type = 3;
					spawn_color = board[r][c];
					max_match_len = 6;
				}
			}
		}


		if (spawn_type == 0 && max_match_len >= 4) {
			for (int r = 0; r < size && spawn_type == 0; r++) {
				for (int c = 0; c < size; c++) {
					if (rowMatched[r][c] || colMatched[r][c]) {
						spawn_r = r;
						spawn_c = c;
						spawn_color = board[r][c];
						if (max_match_len >= 5) spawn_type = 4;
						else if (rowLen == 4) spawn_type = 1;
						else spawn_type = 2;
						break;
					}
				}
			}
		}


		for (int r = 0; r < size; r++) {
			for (int c = 0; c < size; c++) {
				if (rowMatched[r][c] || colMatched[r][c]) {
					if (special[r][c] != 0) {
						trigger_special(board, size, special, state, r, c);
					}
					board[r][c] = -1;
				}
			}
		}

		for (int r = 0; r < size; r++) {
			for (int c = 0; c < size; c++) {
				if (rowMatched[r][c] || colMatched[r][c]) {
					if (r > 0 && board[r - 1][c] == 5) { board[r - 1][c] = -1; state.score += 20; }
					if (r < size - 1 && board[r + 1][c] == 5) { board[r + 1][c] = -1; state.score += 20; }
					if (c > 0 && board[r][c - 1] == 5) { board[r][c - 1] = -1; state.score += 20; }
					if (c < size - 1 && board[r][c + 1] == 5) { board[r][c + 1] = -1; state.score += 20; }
				}
			}
		}

		if (spawn_type != 0 && spawn_r != -1) {
			board[spawn_r][spawn_c] = spawn_color;
			special[spawn_r][spawn_c] = spawn_type;
		}

		return true;
	}
	return false;
}
int get_points(int match_len)
{
	if (match_len == 3) return 30;
	else if (match_len == 4) return 40;
	else if (match_len == 5) return 50;
	else if (match_len == 6) return 60;
	else return 0;
}
void chain_rection(int board[][9], int size, int special[][9], game_state& state) {
	int match_len = 0;
	state.combo_multiplier = 1;

	apply_gravity(board, size, special);
	refill_board(board, size);

	while (crush_matches(board, size, special, state, match_len)) {
		state.score += get_points(match_len) * state.combo_multiplier;
		apply_gravity(board, size, special);
		refill_board(board, size);
		state.combo_multiplier++;
	}
	state.combo_multiplier = 1;
}
void same_game(int board[][9], int size, game_state& state, int special[][9], int level)
{
	fstream write_save;
	write_save.open("savegame.txt", ios::out);
	if (write_save.is_open())
	{
		cout << "File Opened!!!" << endl;
		write_save << state.score << " " << state.moves << " " << level << endl;
		for (int i = 0;i < 9;i++)
		{
			for (int j = 0;j < 9;j++)
			{
				write_save << board[i][j] << " ";
			}
			write_save << endl;
		}
		for (int i = 0;i < 9;i++)
		{
			for (int j = 0;j < 9;j++)
			{
				write_save << special[i][j] << " ";
			}
			write_save << endl;
		}
		write_save.close();
	}
	else {
		cout << " Something went wrong with File!??" << endl;
	}
}
void load_game(int board[][9], int size, game_state& state, int special[][9], int& level)
{
	fstream read_save_state;
	read_save_state.open("savegame.txt", ios::in);
	if (read_save_state.is_open())
	{
		cout << "Opened File Successfully!!!" << endl;
		read_save_state >> state.score >> state.moves >> level;
		state.combo_multiplier = 1;
		for (int i = 0;i < 9;i++)
		{
			for (int j = 0;j < 9;j++)
			{
				read_save_state >> board[i][j];
			}
		}
		for (int i = 0;i < 9;i++)
		{
			for (int j = 0;j < 9;j++)
			{
				read_save_state >> special[i][j];
			}
		}
		read_save_state.close();
	}
	else {
		cout << "somthiong Wen wrong with file!??" << endl;
	}
}
void update_leader_board(const char player_name[], int new_score)
{
	player list[6];
	int count = 0;
	fstream read_score;
	read_score.open("leaderboard.txt", ios::in);
	if (read_score.is_open())
	{
		cout << "File opened Successfully!??" << endl;
		while (count < 5 && read_score.getline(list[count].name, 30))
		{
			read_score >> list[count].score;
			read_score.ignore();
			count++;
		}
		read_score.close();
	}
	else {
		cout << "something went wrong with leaderboard file" << endl;
	}
	bool exists = false;
	for (int i = 0;i < count;i++)
	{
		int m = 0;
		while (list[i].name[m] != '\0' && list[i].name[m] == player_name[m])
		{
			m++;
		}
		if (list[i].name[m] == '\0' && player_name[m] == '\0')
		{
			exists = true;
			if (new_score > list[i].score)
			{
				list[i].score = new_score;
			}
		}
	}
	if (!exists)
	{
		int k = 0;
		while (player_name[k] != '\0')
		{
			list[count].name[k] = player_name[k];
			k++;
		}
		list[count].name[k] = '\0';
		list[count].score = new_score;
		count++;
	}
	for (int i = 0;i < count - 1;i++)
	{
		for (int j = 0;j < count - i - 1;j++)
		{
			if (list[j].score < list[j + 1].score)
			{
				player temp = list[j];
				list[j] = list[j + 1];
				list[j + 1] = temp;
			}
		}
	}
	fstream save_top_score;
	save_top_score.open("leaderboard.txt", ios::out);
	if (save_top_score.is_open())
	{
		int limit = (count < 5) ? count : 5;
		for (int i = 0;i < limit;i++)
		{
			save_top_score << list[i].name << "\n" << list[i].score << endl;
		}
		save_top_score.close();
	}
	else {
		cout << "file not opened to save top 5 score" << endl;
	}
}

bool check_special_combo(int board[][9], int size, int special[][9], game_state& state, int r1, int c1, int r2, int c2)
{
	int sp1 = special[r1][c1];
	int sp2 = special[r2][c2];


	if ((sp1 == 1 || sp1 == 2) && (sp2 == 1 || sp2 == 2))
	{
		special[r1][c1] = 0;
		special[r2][c2] = 0;

		for (int i = 0; i < 9; i++)
		{
			board[r2][i] = -1;
			special[r2][i] = 0;

			board[i][c2] = -1;
			special[i][c2] = 0;
		}
		state.score += 60;
		return true;
	}

	else if (sp1 == 3 && sp2 == 3)
	{
		special[r1][c1] = 0;
		special[r2][c2] = 0;

		for (int i = r2 - 2; i <= r2 + 2; i++)
		{
			for (int j = c2 - 2; j <= c2 + 2; j++)
			{
				if (i >= 0 && i < 9 && j >= 0 && j < 9)
				{
					board[i][j] = -1;
					special[i][j] = 0;
				}
			}
		}
		state.score += 60;
		return true;
	}
	else if (sp1 == 4 && sp2 == 4)
	{
		for (int i = 0; i < 9; i++)
		{
			for (int j = 0; j < 9; j++)
			{
				board[i][j] = -1;
				special[i][j] = 0;
			}
		}
		state.score += 60;
		return true;
	}
	else if (sp1 == 4 || sp2 == 4)
	{
		int br = (sp1 == 4) ? r1 : r2;
		int bc = (sp1 == 4) ? c1 : c2;
		int orow = (sp1 == 4) ? r2 : r1;
		int ocol = (sp1 == 4) ? c2 : c1;
		int other_sp = special[orow][ocol];
		int color = board[orow][ocol];
		board[br][bc] = -1;
		special[br][bc] = 0;
		for (int i = 0; i < 9; i++)
		{
			for (int j = 0; j < 9; j++)
			{
				if (board[i][j] == color)
				{
					if (other_sp == 1 || other_sp == 2)
					{
						special[i][j] = 1 + (i + j) % 2;
						trigger_special(board, size, special, state, i, j);
					}
					else if (other_sp == 3)
					{
						special[i][j] = 3;
						trigger_special(board, size, special, state, i, j);
					}
					else
					{
						board[i][j] = -1;
						special[i][j] = 0;
						state.score += 10;
					}
				}
			}
		}
		state.score += 50;
		return true;
	}

	return false;
}
bool is_valid_swap(int board[][9], int size, int special[][9], game_state& state, int r1, int c1, int r2, int c2)
{

	int diff_r = r1 - r2;
	if (diff_r < 0) diff_r = -diff_r;
	int diff_c = c1 - c2;
	if (diff_c < 0) diff_c = -diff_c;

	if (diff_r + diff_c != 1)
	{
		return false;
	}

	if (board[r1][c1] == 5 || board[r2][c2] == 5)
	{
		return false;
	}


	if (check_special_combo(board, size, special, state, r1, c1, r2, c2))
	{
		return true;
	}


	int temp = board[r1][c1];
	board[r1][c1] = board[r2][c2];
	board[r2][c2] = temp;

	int temp_sp = special[r1][c1];
	special[r1][c1] = special[r2][c2];
	special[r2][c2] = temp_sp;


	bool matched[9][9] = { false };
	int len = 0;
	bool h_ok = match_in_row(board, size, matched, len);
	bool v_ok = match_in_col(board, size, matched, len);

	if (h_ok || v_ok)
	{
		return true;
	}


	temp = board[r1][c1];
	board[r1][c1] = board[r2][c2];
	board[r2][c2] = temp;

	temp_sp = special[r1][c1];
	special[r1][c1] = special[r2][c2];
	special[r2][c2] = temp_sp;

	return false;
}


bool find_hint(int board[][9], int special[][9], int size, int& r1, int& c1, int& r2, int& c2)
{
	for (int r = 0; r < size; r++)
	{
		for (int c = 0; c < size; c++)
		{
			for (int d = 0; d < 2; d++)
			{
				int nr = r;
				int nc = c;
				if (d == 0) nc = c + 1;
				else nr = r + 1;
				if (nr >= size || nc >= size) continue;
				if (board[r][c] < 0 || board[r][c] > 4 || board[nr][nc] < 0 || board[nr][nc] > 4) continue;

				int a = special[r][c];
				int b = special[nr][nc];
				bool ok = (a == 4 || b == 4) || ((a == 1 || a == 2) && (b == 1 || b == 2)) || (a == 3 && b == 3);
				if (!ok)
				{
					int temp = board[r][c];
					board[r][c] = board[nr][nc];
					board[nr][nc] = temp;
					bool matched[9][9] = { false };
					int len = 0;
					ok = match_in_row(board, size, matched, len) || match_in_col(board, size, matched, len);
					temp = board[r][c];
					board[r][c] = board[nr][nc];
					board[nr][nc] = temp;
				}
				if (ok)
				{
					r1 = r;
					c1 = c;
					r2 = nr;
					c2 = nc;
					return true;
				}
			}
		}
	}
	return false;
}

int main()
{
	int match_length = 0;
	srand(static_cast<unsigned>(time(0)));
	int board[9][9] = { 0 }, special[9][9] = { 0 };
	game_state state = { 0, 20, 1 };
	init_board(board, 9, 1);

	sf::RenderWindow window(sf::VideoMode({ 640, 730 }), "Candy Crush");
	window.setFramerateLimit(60);
	sf::Font font("C:/Windows/Fonts/arial.ttf");

	sf::Texture bgTex;
	std::optional<sf::Sprite> bgSprite;
	if (bgTex.loadFromFile("images/background.png") || bgTex.loadFromFile("images/background.jpg")) {
		bgSprite.emplace(bgTex);
		bgSprite->setScale({ 640.0f / bgTex.getSize().x, 730.0f / bgTex.getSize().y });
	}

	sf::Texture candyTex[5];
	std::optional<sf::Sprite> candySprite[5];
	for (int i = 0; i < 5; i++) {
		char pathPng[25] = "images/candy0.png";
		char pathJpg[25] = "images/candy0.jpg";
		pathPng[12] = static_cast<char>(i + '0');
		pathJpg[12] = static_cast<char>(i + '0');

		sf::Image img;
		if (img.loadFromFile(pathPng) || img.loadFromFile(pathJpg)) {
			for (unsigned y = 0; y < img.getSize().y; y++)
				for (unsigned x = 0; x < img.getSize().x; x++)
					if (img.getPixel({ x, y }).r > 235 && img.getPixel({ x, y }).g > 235 && img.getPixel({ x, y }).b > 235)
						img.setPixel({ x, y }, sf::Color::Transparent);
			if (candyTex[i].loadFromImage(img)) {
				candySprite[i].emplace(candyTex[i]);
				candySprite[i]->setScale({ 50.0f / candyTex[i].getSize().x, 50.0f / candyTex[i].getSize().y });
			}
		}
	}

	sf::Color gemColors[5] = { sf::Color(255,65,95), sf::Color(255,205,25), sf::Color(45,215,115), sf::Color(30,185,255), sf::Color(195,75,255) };
	int screen = 0, selectedRow = -1, selectedCol = -1, nameLen = 0, level = 1;
	bool scoreSaved = false;
	char playerName[30] = "";
	sf::Clock idleClock, animClock;
	bool hintOn = false, animating = false, animValid = false;
	int hintR1 = 0, hintC1 = 0, hintR2 = 0, hintC2 = 0;
	int animR1 = 0, animC1 = 0, animR2 = 0, animC2 = 0;
	float animT = 0.0f;

	while (window.isOpen()) {
		sf::Vector2i mousePos = sf::Mouse::getPosition(window);
		int targetScore = level * 1500 + 250 * level * (level - 1);

		while (const optional event = window.pollEvent()) {
			if (event->is<sf::Event::Closed>()) window.close();

			if (const auto* txt = event->getIf<sf::Event::TextEntered>()) {
				if (screen == 0) {
					if (txt->unicode == 8 && nameLen > 0) {
						playerName[--nameLen] = '\0';
					}
					else if (txt->unicode >= 32 && txt->unicode < 127 && nameLen < 20) {
						playerName[nameLen++] = static_cast<char>(txt->unicode);
						playerName[nameLen] = '\0';
					}
				}
			}

			if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
				if (screen == 0 && key->code == sf::Keyboard::Key::Enter) {
					if (nameLen == 0) {
						const char* def = "Player";
						for (int k = 0; def[k] != '\0'; k++) { playerName[k] = def[k]; nameLen = k + 1; }
						playerName[nameLen] = '\0';
					}
					screen = 1;
				}
				else if (screen == 2) {
					if (key->code == sf::Keyboard::Key::S) same_game(board, 9, state, special, level);
					else if (key->code == sf::Keyboard::Key::L) { load_game(board, 9, state, special, level); hintOn = false; animating = false; idleClock.restart(); }
					else if (key->code == sf::Keyboard::Key::Escape) screen = 1;
				}
				else if ((screen == 3 || screen == 4) && key->code == sf::Keyboard::Key::Escape) {
					screen = 1;
				}
			}

			if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
				if (mouse->button == sf::Mouse::Button::Left) {
					float mx = static_cast<float>(mouse->position.x);
					float my = static_cast<float>(mouse->position.y);

					if (screen == 0 && mx >= 180.0f && mx <= 460.0f && my >= 430.0f && my <= 488.0f) {
						if (nameLen == 0) {
							const char* def = "Player";
							for (int k = 0; def[k] != '\0'; k++) { playerName[k] = def[k]; nameLen = k + 1; }
							playerName[nameLen] = '\0';
						}
						screen = 1;
					}
					else if (screen == 1 && mx >= 170.0f && mx <= 470.0f) {
						if (my >= 250.0f && my <= 305.0f) {
							level = 1;
							state = { 0, 20, 1 };
							selectedRow = selectedCol = -1;
							scoreSaved = false;
							for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++) special[r][c] = 0;
							init_board(board, 9, level);
							screen = 2; hintOn = false; animating = false; idleClock.restart();
						}
						else if (my >= 325.0f && my <= 380.0f) {
							load_game(board, 9, state, special, level);
							selectedRow = selectedCol = -1;
							scoreSaved = false;
							screen = 2; hintOn = false; animating = false; idleClock.restart();
						}
						else if (my >= 400.0f && my <= 455.0f) {
							screen = 3;
						}
						else if (my >= 475.0f && my <= 530.0f) {
							window.close();
						}
					}
					else if (screen == 2 && !animating && state.moves > 0 && mx >= 32.0f && my >= 115.0f) {
						idleClock.restart();
						hintOn = false;
						int col = static_cast<int>((mx - 32.0f) / 64.0f);
						int row = static_cast<int>((my - 115.0f) / 64.0f);
						if (row >= 0 && row < 9 && col >= 0 && col < 9) {
							if (selectedRow == -1) {
								if (board[row][col] != 5) {
									selectedRow = row;
									selectedCol = col;
								}
							}
							else {
								int dr = selectedRow - row;
								int dc = selectedCol - col;
								if (dr < 0) dr = -dr;
								if (dc < 0) dc = -dc;
								if (dr + dc == 1) {
									animValid = is_valid_swap(board, 9, special, state, selectedRow, selectedCol, row, col);
									animR1 = selectedRow;
									animC1 = selectedCol;
									animR2 = row;
									animC2 = col;
									animating = true;
									animClock.restart();
								}
								selectedRow = -1;
								selectedCol = -1;
							}
						}
					}
					else if (screen == 3 && mx >= 190.0f && mx <= 450.0f && my >= 580.0f && my <= 635.0f) {
						screen = 1;
					}
					else if (screen == 4 && mx >= 190.0f && mx <= 450.0f && my >= 540.0f && my <= 595.0f) {
						if (state.score >= targetScore) {
							level++;
							int nextMoves = 21 - level;
							if (nextMoves < 12) nextMoves = 12;
							state = { state.score, nextMoves, 1 };
							selectedRow = selectedCol = -1;
							for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++) special[r][c] = 0;
							init_board(board, 9, level);
							screen = 2; hintOn = false; animating = false; idleClock.restart();
						}
						else {
							screen = 1;
						}
					}
				}
			}
		}

		if (screen == 2 && animating) {
			animT = animClock.getElapsedTime().asSeconds() / 0.25f;
			if (animT >= 1.0f) {
				animT = 1.0f;
				animating = false;
				idleClock.restart();
				if (animValid) {
					state.moves--;
					chain_rection(board, 9, special, state);
					int h1, h2, h3, h4;
					if (!find_hint(board, special, 9, h1, h2, h3, h4)) {
						for (int r = 0; r < 9; r++) for (int c = 0; c < 9; c++) special[r][c] = 0;
						init_board(board, 9, level);
					}
					if (state.score >= targetScore) {
						update_leader_board(playerName, state.score);
						screen = 4;
					}
					else if (state.moves <= 0) {
						if (!scoreSaved) {
							update_leader_board(playerName, state.score);
							scoreSaved = true;
						}
						screen = 4;
					}
				}
			}
		}
		if (screen == 2 && !animating && !hintOn && state.moves > 0 && idleClock.getElapsedTime().asSeconds() > 5.0f) {
			hintOn = find_hint(board, special, 9, hintR1, hintC1, hintR2, hintC2);
		}

		window.clear(sf::Color(15, 28, 56));
		if (bgSprite.has_value()) window.draw(*bgSprite);

		if (screen == 0) {
			sf::RectangleShape card({ 460.0f, 390.0f });
			card.setPosition({ 90.0f, 155.0f });
			card.setFillColor(sf::Color(15, 28, 56, 235));
			card.setOutlineThickness(3.0f);
			card.setOutlineColor(sf::Color(255, 215, 0));
			window.draw(card);

			sf::Text title(font, "CANDY CRUSH", 42);
			title.setStyle(sf::Text::Bold);
			title.setFillColor(sf::Color(255, 215, 0));
			title.setOutlineThickness(2.5f);
			title.setOutlineColor(sf::Color::Black);
			title.setOrigin({ title.getLocalBounds().size.x / 2.0f, 0.0f });
			title.setPosition({ 320.0f, 185.0f });
			window.draw(title);

			sf::Text prompt(font, "Enter Your Name to Begin", 20);
			prompt.setFillColor(sf::Color(180, 220, 255));
			prompt.setOrigin({ prompt.getLocalBounds().size.x / 2.0f, 0.0f });
			prompt.setPosition({ 320.0f, 265.0f });
			window.draw(prompt);

			sf::RectangleShape inputBox({ 340.0f, 54.0f });
			inputBox.setPosition({ 150.0f, 315.0f });
			inputBox.setFillColor(sf::Color(26, 48, 92));
			inputBox.setOutlineThickness(2.5f);
			inputBox.setOutlineColor(sf::Color(65, 165, 245));
			window.draw(inputBox);

			sf::Text nameTxt(font, nameLen == 0 ? "Type here..." : playerName, 22);
			nameTxt.setStyle(sf::Text::Bold);
			nameTxt.setFillColor(nameLen == 0 ? sf::Color(140, 165, 200) : sf::Color::White);
			nameTxt.setOrigin({ nameTxt.getLocalBounds().size.x / 2.0f, 0.0f });
			nameTxt.setPosition({ 320.0f, 328.0f });
			window.draw(nameTxt);

			bool hover = (mousePos.x >= 180 && mousePos.x <= 460 && mousePos.y >= 430 && mousePos.y <= 488);
			sf::RectangleShape contBtn({ 280.0f, 58.0f });
			contBtn.setPosition({ 180.0f, 430.0f });
			contBtn.setFillColor(hover ? sf::Color::White : sf::Color(46, 204, 113));
			window.draw(contBtn);

			sf::Text contTxt(font, "CONTINUE", 22);
			contTxt.setStyle(sf::Text::Bold);
			contTxt.setFillColor(sf::Color(15, 28, 56));
			contTxt.setOrigin({ contTxt.getLocalBounds().size.x / 2.0f, 0.0f });
			contTxt.setPosition({ 320.0f, 445.0f });
			window.draw(contTxt);
		}
		else if (screen == 1) {
			sf::RectangleShape card({ 460.0f, 490.0f });
			card.setPosition({ 90.0f, 95.0f });
			card.setFillColor(sf::Color(15, 28, 56, 235));
			card.setOutlineThickness(3.0f);
			card.setOutlineColor(sf::Color(65, 165, 245));
			window.draw(card);

			sf::Text title(font, "CANDY CRUSH", 42);
			title.setStyle(sf::Text::Bold);
			title.setFillColor(sf::Color(255, 215, 0));
			title.setOutlineThickness(2.5f);
			title.setOutlineColor(sf::Color::Black);
			title.setOrigin({ title.getLocalBounds().size.x / 2.0f, 0.0f });
			title.setPosition({ 320.0f, 120.0f });
			window.draw(title);

			char welcomeStr[50] = "Player: ";
			int wi = 8, pi = 0;
			while (playerName[pi] != '\0') welcomeStr[wi++] = playerName[pi++];
			welcomeStr[wi] = '\0';

			sf::Text welcome(font, welcomeStr, 19);
			welcome.setFillColor(sf::Color(80, 245, 165));
			welcome.setOrigin({ welcome.getLocalBounds().size.x / 2.0f, 0.0f });
			welcome.setPosition({ 320.0f, 185.0f });
			window.draw(welcome);

			const char* labels[4] = { "PLAY NEW GAME", "LOAD SAVED GAME", "LEADERBOARD", "EXIT GAME" };
			sf::Color colors[4] = { sf::Color(46,204,113), sf::Color(52,152,219), sf::Color(241,196,15), sf::Color(231,76,60) };
			for (int b = 0; b < 4; b++) {
				float yPos = 250.0f + b * 75.0f;
				bool hover = (mousePos.x >= 170 && mousePos.x <= 470 && mousePos.y >= yPos && mousePos.y <= yPos + 55);
				sf::RectangleShape btn({ 300.0f, 55.0f });
				btn.setPosition({ 170.0f, yPos });
				btn.setFillColor(hover ? sf::Color::White : colors[b]);
				window.draw(btn);

				sf::Text btnText(font, labels[b], 20);
				btnText.setStyle(sf::Text::Bold);
				btnText.setFillColor(sf::Color(15, 28, 56));
				btnText.setOrigin({ btnText.getLocalBounds().size.x / 2.0f, 0.0f });
				btnText.setPosition({ 320.0f, yPos + 15.0f });
				window.draw(btnText);
			}
		}
		else if (screen == 2) {
			sf::RectangleShape hudPanel({ 584.0f, 88.0f });
			hudPanel.setPosition({ 28.0f, 12.0f });
			hudPanel.setFillColor(sf::Color(15, 28, 56, 235));
			hudPanel.setOutlineThickness(2.0f);
			hudPanel.setOutlineColor(sf::Color(65, 165, 245));
			window.draw(hudPanel);
			char scoreStr[40] = "SCORE: ";
			int si = 7, temp = state.score;
			if (temp == 0) scoreStr[si++] = '0';
			else {
				char rev[15];
				int ri = 0;
				while (temp > 0) { rev[ri++] = static_cast<char>((temp % 10) + '0'); temp /= 10; }
				while (ri > 0) scoreStr[si++] = rev[--ri];
			}
			scoreStr[si++] = '/';
			temp = targetScore;
			char revT[15];
			int rti = 0;
			while (temp > 0) { revT[rti++] = static_cast<char>((temp % 10) + '0'); temp /= 10; }
			while (rti > 0) scoreStr[si++] = revT[--rti];
			scoreStr[si] = '\0';
			sf::Text scoreTxt(font, scoreStr, 20);
			scoreTxt.setStyle(sf::Text::Bold);
			scoreTxt.setFillColor(sf::Color(255, 215, 0));
			scoreTxt.setOutlineThickness(2.0f);
			scoreTxt.setOutlineColor(sf::Color::Black);
			scoreTxt.setPosition({ 42.0f, 20.0f });
			window.draw(scoreTxt);
			char lvlStr[20] = "LVL: ";
			int li = 5;
			temp = level;
			char revL[10];
			int rli = 0;
			while (temp > 0) { revL[rli++] = static_cast<char>((temp % 10) + '0'); temp /= 10; }
			while (rli > 0) lvlStr[li++] = revL[--rli];
			lvlStr[li] = '\0';
			sf::Text lvlTxt(font, lvlStr, 20);
			lvlTxt.setStyle(sf::Text::Bold);
			lvlTxt.setFillColor(sf::Color(100, 210, 255));
			lvlTxt.setOutlineThickness(2.0f);
			lvlTxt.setOutlineColor(sf::Color::Black);
			lvlTxt.setPosition({ 310.0f, 20.0f });
			window.draw(lvlTxt);
			char movesStr[25] = "MOVES: ";
			int mi = 7;
			temp = state.moves;
			if (temp <= 0) movesStr[mi++] = '0';
			else {
				char rev[15];
				int ri = 0;
				while (temp > 0) { rev[ri++] = static_cast<char>((temp % 10) + '0'); temp /= 10; }
				while (ri > 0) movesStr[mi++] = rev[--ri];
			}
			movesStr[mi] = '\0';
			sf::Text movesTxt(font, movesStr, 20);
			movesTxt.setStyle(sf::Text::Bold);
			movesTxt.setFillColor(state.moves <= 5 ? sf::Color(255, 85, 95) : sf::Color(80, 245, 165));
			movesTxt.setOutlineThickness(2.0f);
			movesTxt.setOutlineColor(sf::Color::Black);
			movesTxt.setPosition({ 465.0f, 20.0f });
			window.draw(movesTxt);
			sf::Text keyHint(font, "[S] Save Game    |    [L] Load Game    |    [ESC] Main Menu", 16);
			keyHint.setStyle(sf::Text::Bold);
			keyHint.setFillColor(sf::Color(200, 225, 255));
			keyHint.setOrigin({ keyHint.getLocalBounds().size.x / 2.0f, 0.0f });
			keyHint.setPosition({ 320.0f, 62.0f });
			window.draw(keyHint);
			sf::RectangleShape boardFrame({ 588.0f, 588.0f });
			boardFrame.setPosition({ 26.0f, 109.0f });
			boardFrame.setFillColor(sf::Color(15, 28, 56, 210));
			boardFrame.setOutlineThickness(3.0f);
			boardFrame.setOutlineColor(sf::Color(65, 165, 245));
			window.draw(boardFrame);
			auto drawPiece = [&](int type, int sp, float px, float py) {
				if (type == 5) {
					sf::RectangleShape block({ 52.0f, 52.0f });
					block.setPosition({ px + 6.0f, py + 6.0f });
					block.setFillColor(sf::Color(120, 72, 38));
					block.setOutlineThickness(3.0f);
					block.setOutlineColor(sf::Color(70, 40, 20));
					window.draw(block);
				}
				else if (type >= 0 && type < 5) {
					if (candySprite[type].has_value()) {
						candySprite[type]->setPosition({ px + 7.0f, py + 7.0f });
						window.draw(*candySprite[type]);
					}
					else {
						sf::CircleShape gem(23.0f);
						gem.setPosition({ px + 9.0f, py + 9.0f });
						gem.setFillColor(gemColors[type]);
						window.draw(gem);
					}
					if (sp == 1) {
						sf::RectangleShape s({ 44.0f, 6.0f });
						s.setPosition({ px + 10.0f, py + 29.0f });
						window.draw(s);
					}
					else if (sp == 2) {
						sf::RectangleShape s({ 6.0f, 44.0f });
						s.setPosition({ px + 29.0f, py + 10.0f });
						window.draw(s);
					}
					else if (sp == 3) {
						sf::RectangleShape w({ 48.0f, 48.0f });
						w.setPosition({ px + 8.0f, py + 8.0f });
						w.setFillColor(sf::Color::Transparent);
						w.setOutlineThickness(3.0f);
						w.setOutlineColor(sf::Color(255, 215, 0));
						window.draw(w);
					}
					else if (sp == 4) {
						sf::CircleShape b(12.0f);
						b.setPosition({ px + 20.0f, py + 20.0f });
						b.setFillColor(sf::Color(255, 80, 180));
						window.draw(b);
					}
				}
				};
			bool blink = (static_cast<int>(idleClock.getElapsedTime().asSeconds() * 2.0f) % 2) == 0;
			for (int r = 0; r < 9; r++) {
				for (int c = 0; c < 9; c++) {
					float px = 32.0f + c * 64.0f, py = 115.0f + r * 64.0f;
					sf::RectangleShape cell({ 60.0f, 60.0f });
					cell.setPosition({ px + 2.0f, py + 2.0f });
					cell.setFillColor(((r + c) % 2 == 0) ? sf::Color(32, 68, 118, 225) : sf::Color(22, 48, 88, 225));
					if (r == selectedRow && c == selectedCol) {
						cell.setFillColor(sf::Color(55, 115, 175));
						cell.setOutlineThickness(3.0f);
						cell.setOutlineColor(sf::Color(255, 215, 0));
					}
					window.draw(cell);
					bool moving = animating && ((r == animR1 && c == animC1) || (r == animR2 && c == animC2));
					if (!moving) drawPiece(board[r][c], special[r][c], px, py);
					if (hintOn && blink && ((r == hintR1 && c == hintC1) || (r == hintR2 && c == hintC2))) {
						sf::RectangleShape hintBox({ 56.0f, 56.0f });
						hintBox.setPosition({ px + 4.0f, py + 4.0f });
						hintBox.setFillColor(sf::Color::Transparent);
						hintBox.setOutlineThickness(3.0f);
						hintBox.setOutlineColor(sf::Color(80, 255, 120));
						window.draw(hintBox);
					}
				}
			}
			if (animating) {
				float f = animValid ? (1.0f - animT) : ((animT < 0.5f) ? animT * 2.0f : (1.0f - animT) * 2.0f);
				for (int k = 0; k < 2; k++) {
					int ar = (k == 0) ? animR1 : animR2;
					int ac = (k == 0) ? animC1 : animC2;
					int br = (k == 0) ? animR2 : animR1;
					int bc = (k == 0) ? animC2 : animC1;
					float px = 32.0f + ac * 64.0f + (bc - ac) * 64.0f * f;
					float py = 115.0f + ar * 64.0f + (br - ar) * 64.0f * f;
					drawPiece(board[ar][ac], special[ar][ac], px, py);
				}
			}
		}
		else if (screen == 3) {
			sf::RectangleShape lbCard({ 460.0f, 560.0f });
			lbCard.setPosition({ 90.0f, 90.0f });
			lbCard.setFillColor(sf::Color(15, 28, 56, 235));
			lbCard.setOutlineThickness(3.0f);
			lbCard.setOutlineColor(sf::Color(255, 215, 0));
			window.draw(lbCard);
			sf::Text lbTitle(font, "TOP 5 LEADERBOARD", 34);
			lbTitle.setStyle(sf::Text::Bold);
			lbTitle.setFillColor(sf::Color(255, 215, 0));
			lbTitle.setOutlineThickness(2.0f);
			lbTitle.setOutlineColor(sf::Color::Black);
			lbTitle.setOrigin({ lbTitle.getLocalBounds().size.x / 2.0f, 0.0f });
			lbTitle.setPosition({ 320.0f, 115.0f });
			window.draw(lbTitle);
			player list[6];
			int count = 0;
			ifstream read_lb("leaderboard.txt");
			if (read_lb.is_open()) {
				while (count < 5 && read_lb.getline(list[count].name, 30)) {
					read_lb >> list[count].score;
					read_lb.ignore();
					count++;
				}
				read_lb.close();
			}
			for (int i = 0; i < count; i++) {
				char lineStr[60];
				int li = 0;
				lineStr[li++] = '#';
				lineStr[li++] = static_cast<char>((i + 1) + '0');
				lineStr[li++] = ' ';
				lineStr[li++] = ' ';
				for (int k = 0; list[i].name[k] != '\0'; k++) lineStr[li++] = list[i].name[k];
				lineStr[li++] = ' ';
				lineStr[li++] = '-';
				lineStr[li++] = ' ';
				int temp = list[i].score;
				if (temp == 0) lineStr[li++] = '0';
				else {
					char rev[15];
					int ri = 0;
					while (temp > 0) { rev[ri++] = static_cast<char>((temp % 10) + '0'); temp /= 10; }
					while (ri > 0) lineStr[li++] = rev[--ri];
				}
				lineStr[li] = '\0';
				sf::Text entry(font, lineStr, 24);
				entry.setStyle(sf::Text::Bold);
				entry.setFillColor(i == 0 ? sf::Color(255, 215, 0) : sf::Color::White);
				entry.setOutlineThickness(1.5f);
				entry.setOutlineColor(sf::Color::Black);
				entry.setOrigin({ entry.getLocalBounds().size.x / 2.0f, 0.0f });
				entry.setPosition({ 320.0f, 195.0f + i * 60.0f });
				window.draw(entry);
			}
			sf::RectangleShape backBtn({ 260.0f, 55.0f });
			backBtn.setPosition({ 190.0f, 580.0f });
			backBtn.setFillColor(sf::Color(65, 165, 245));
			window.draw(backBtn);
			sf::Text backTxt(font, "BACK TO MENU", 20);
			backTxt.setStyle(sf::Text::Bold);
			backTxt.setFillColor(sf::Color(15, 28, 56));
			backTxt.setOrigin({ backTxt.getLocalBounds().size.x / 2.0f, 0.0f });
			backTxt.setPosition({ 320.0f, 595.0f });
			window.draw(backTxt);
		}
		else if (screen == 4) {
			sf::RectangleShape endCard({ 460.0f, 460.0f });
			endCard.setPosition({ 90.0f, 160.0f });
			endCard.setFillColor(sf::Color(15, 28, 56, 235));
			endCard.setOutlineThickness(3.0f);
			endCard.setOutlineColor(sf::Color(65, 165, 245));
			window.draw(endCard);
			bool won = (state.score >= targetScore);
			sf::Text endTxt(font, won ? "LEVEL COMPLETE!" : "GAME OVER!", 38);
			endTxt.setStyle(sf::Text::Bold);
			endTxt.setFillColor(won ? sf::Color(46, 204, 113) : sf::Color(255, 80, 90));
			endTxt.setOutlineThickness(2.5f);
			endTxt.setOutlineColor(sf::Color::Black);
			endTxt.setOrigin({ endTxt.getLocalBounds().size.x / 2.0f, 0.0f });
			endTxt.setPosition({ 320.0f, 225.0f });
			window.draw(endTxt);
			char finalStr[60];
			int fi = 0;
			for (int k = 0; playerName[k] != '\0'; k++) finalStr[fi++] = playerName[k];
			const char* mid = "'s Score: ";
			for (int k = 0; mid[k] != '\0'; k++) finalStr[fi++] = mid[k];
			int temp = state.score;
			if (temp == 0) finalStr[fi++] = '0';
			else {
				char rev[15];
				int ri = 0;
				while (temp > 0) { rev[ri++] = static_cast<char>((temp % 10) + '0'); temp /= 10; }
				while (ri > 0) finalStr[fi++] = rev[--ri];
			}
			finalStr[fi] = '\0';
			sf::Text scTxt(font, finalStr, 26);
			scTxt.setStyle(sf::Text::Bold);
			scTxt.setFillColor(sf::Color(255, 215, 0));
			scTxt.setOutlineThickness(2.0f);
			scTxt.setOutlineColor(sf::Color::Black);
			scTxt.setOrigin({ scTxt.getLocalBounds().size.x / 2.0f, 0.0f });
			scTxt.setPosition({ 320.0f, 320.0f });
			window.draw(scTxt);
			sf::RectangleShape actionBtn({ 260.0f, 55.0f });
			actionBtn.setPosition({ 190.0f, 540.0f });
			actionBtn.setFillColor(won ? sf::Color(46, 204, 113) : sf::Color(52, 152, 219));
			window.draw(actionBtn);
			sf::Text actionTxt(font, won ? "NEXT LEVEL" : "MAIN MENU", 20);
			actionTxt.setStyle(sf::Text::Bold);
			actionTxt.setFillColor(won ? sf::Color(15, 28, 56) : sf::Color::White);
			actionTxt.setOrigin({ actionTxt.getLocalBounds().size.x / 2.0f, 0.0f });
			actionTxt.setPosition({ 320.0f, 555.0f });
			window.draw(actionTxt);
		}
		window.display();
	}
	return 0;
}