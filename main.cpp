#include <iostream>
#include <vector>
#include <string>
#include <ctime>
#include <cstdlib>
#include <fstream>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include "amthanh.h"

// Kích thước cửa sổ và lưới
const int SCREEN_WIDTH = 480;
const int SCREEN_HEIGHT = 600;
const int GRID_SIZE = 4;
const int TILE_SIZE = 100;
const int BORDER_SIZE = 16;
const std::string BEST_SCORE_FILE= "bestscore.txt";

// Biến toàn cục
SDL_Window* gWindow = NULL;
SDL_Renderer* gRenderer = NULL;
TTF_Font* gFont = NULL;
TTF_Font* gFontSmall = NULL; 
TTF_Font* gFontTile = NULL; 
SDL_Rect newGameButtonRect;  

int board[GRID_SIZE][GRID_SIZE];
int score = 0;
int bestscore =0;

// Màu sắc cho các ô số
SDL_Color getTileColor(int value) {
    switch (value) {
        case 2:    return {255, 253, 138, 255};
        case 4:    return {184, 255, 177, 255};
        case 8:    return {119, 255, 214, 255};
        case 16:   return {135, 206, 250, 255};
        case 32:   return {102, 178, 255, 255};
        case 64:   return {178, 102, 255, 255};
        case 128:  return {204, 102, 255, 255};
        case 256:  return {255, 153, 255, 255};
        case 512:  return {255, 102, 178, 255};
        case 1024: return {255, 102, 102, 255};
        case 2048: return {255, 204, 102, 255};
        default:   return {205, 193, 180, 255};
    }
}

// Khởi tạo SDL, cửa sổ, renderer và font
bool init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cout << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    gWindow = SDL_CreateWindow("2048 Game", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (gWindow == NULL) {
        std::cout << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    gRenderer = SDL_CreateRenderer(gWindow, -1, SDL_RENDERER_ACCELERATED);
    if (gRenderer == NULL) {
        std::cout << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    if (TTF_Init() == -1) {
        std::cout << "SDL_ttf could not initialize! TTF_Error: " << TTF_GetError() << std::endl;
        return false;
    }
    gFont = TTF_OpenFont("arial.ttf", 28); 
    gFontSmall = TTF_OpenFont("arial.ttf", 20); 
    gFontTile = TTF_OpenFont("baloo2.ttf", 45); 
    
    if (gFont == NULL || gFontSmall == NULL || gFontTile == NULL) { 
        std::cout << "Failed to load font! TTF_Error: " << TTF_GetError() << std::endl;
        return false;
    }
    return true;
}

// Giải phóng tài nguyên
void close() {
    TTF_CloseFont(gFont);
    TTF_CloseFont(gFontSmall); 
    TTF_CloseFont(gFontTile); 
    SDL_DestroyRenderer(gRenderer);
    SDL_DestroyWindow(gWindow);
    gWindow = NULL;
    gRenderer = NULL;
    gFont = NULL;
    gFontSmall = NULL; 
    gFontTile = NULL;
    TTF_Quit();
    SDL_Quit();
}

//Lưu Bestscore
void saveBestScore() {
    std::ofstream file(BEST_SCORE_FILE);
    if (file.is_open()) {
        file << bestscore;
        file.close();
    }
}

//Tải Bestscore
void loadBestScore() {
    std::ifstream file(BEST_SCORE_FILE);
    if (file.is_open()) {
        file >> bestscore;
        file.close();
    } else {
        bestscore = 0;
    }
}
SDL_Color getTextColor(int value) {
    if (value <= 4)
        return {120, 110, 100, 255}; 
    else
        return {255, 255, 255, 255}; 
}
//Thua
void showGameOver() {
    SDL_Color red = {255, 0, 0, 255};
    SDL_Surface* surface = TTF_RenderText_Blended(gFont, "GAME OVER", red);
    SDL_Texture* texture = SDL_CreateTextureFromSurface(gRenderer, surface);

    int textW = surface->w;
    int textH = surface->h;
    SDL_Rect textRect = { (SCREEN_WIDTH - textW) / 2, (SCREEN_HEIGHT - textH) / 2, textW, textH };

    SDL_RenderCopy(gRenderer, texture, NULL, &textRect);
    SDL_RenderPresent(gRenderer);

    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}


// Vẽ một ô số
void drawTile(int x, int y, int value) {
    if (value == 0) return; 

    SDL_Rect tileRect = {
        x * (TILE_SIZE + BORDER_SIZE) + BORDER_SIZE,
        y * (TILE_SIZE + BORDER_SIZE) + BORDER_SIZE + 120, 
        TILE_SIZE,
        TILE_SIZE
    };

    SDL_Color color = getTileColor(value);
    SDL_SetRenderDrawColor(gRenderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(gRenderer, &tileRect); 

    // Vẽ giá trị
    SDL_Color textColor = getTextColor(value);
    std::string text = std::to_string(value);
    
    SDL_Surface* textSurface = TTF_RenderText_Blended(gFontTile, text.c_str(), textColor); 
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(gRenderer, textSurface);

    int textWidth = textSurface->w;
    int textHeight = textSurface->h;
    SDL_Rect textRect = {tileRect.x + (TILE_SIZE - textWidth) / 2, tileRect.y + (TILE_SIZE - textHeight) / 2, textWidth, textHeight};

    SDL_RenderCopy(gRenderer, textTexture, NULL, &textRect);

    SDL_FreeSurface(textSurface);
    SDL_DestroyTexture(textTexture);
}

// Vẽ toàn bộ bảng game và điểm số
void drawBoard() {
    // Nền
    SDL_SetRenderDrawColor(gRenderer, 250, 248, 239, 255);
    SDL_RenderClear(gRenderer);

    // Khung lưới
    SDL_Rect gridBg = {BORDER_SIZE / 2, 120 + BORDER_SIZE / 2, 4 * TILE_SIZE + 5 * BORDER_SIZE - BORDER_SIZE/2, 4 * TILE_SIZE + 5 * BORDER_SIZE - BORDER_SIZE/2};
    SDL_SetRenderDrawColor(gRenderer, 187, 173, 160, 255);
    SDL_RenderFillRect(gRenderer, &gridBg);

    // Vẽ các ô trống (nền)
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            SDL_Rect tileBg = {j * (TILE_SIZE + BORDER_SIZE) + BORDER_SIZE, i * (TILE_SIZE + BORDER_SIZE) + BORDER_SIZE + 120, TILE_SIZE, TILE_SIZE};
            SDL_SetRenderDrawColor(gRenderer, 205, 193, 180, 255);
            SDL_RenderFillRect(gRenderer, &tileBg); 
        }
    }

    SDL_Color textColor = {119, 110, 101, 255};
    int scoreTextHeight = 0;
    int bestScoreTextHeight = 0; 

    // Vẽ điểm số hiện tại
    std::string scoreText = "Score: " + std::to_string(score);
    SDL_Surface* scoreSurface = TTF_RenderText_Blended(gFont, scoreText.c_str(), textColor); 
    SDL_Texture* scoreTexture = SDL_CreateTextureFromSurface(gRenderer, scoreSurface); 
    SDL_Rect scoreRect = {BORDER_SIZE, BORDER_SIZE, scoreSurface->w, scoreSurface->h};
    SDL_RenderCopy(gRenderer, scoreTexture, NULL, &scoreRect);
    
    scoreTextHeight = scoreSurface->h; 

    SDL_FreeSurface(scoreSurface);
    SDL_DestroyTexture(scoreTexture);

    // Vẽ Best Score
    std::string bestScoreText = "Best: " + std::to_string(bestscore); 
    SDL_Surface* bestSurface = TTF_RenderText_Blended(gFont, bestScoreText.c_str(), textColor);
    if (bestSurface == NULL) {
        bestScoreTextHeight = scoreTextHeight; 
    } else {
        SDL_Texture* bestTexture = SDL_CreateTextureFromSurface(gRenderer, bestSurface);
        if (bestTexture != NULL) {
            SDL_Rect bestRect = {
                BORDER_SIZE, 
                BORDER_SIZE + scoreTextHeight + 5, 
                bestSurface->w, 
                bestSurface->h
            };
            SDL_RenderCopy(gRenderer, bestTexture, NULL, &bestRect);
            SDL_DestroyTexture(bestTexture);
        }
        
        bestScoreTextHeight = bestSurface->h; 
        SDL_FreeSurface(bestSurface); 
    }

    // Vẽ nút New Game
    int buttonWidth = 120;
    int buttonHeight = 40;

    int totalTextAreaHeight = scoreTextHeight + 5 + bestScoreTextHeight;
    newGameButtonRect = {
        SCREEN_WIDTH - buttonWidth - BORDER_SIZE, 
        BORDER_SIZE + (totalTextAreaHeight - buttonHeight) / 2, 
        buttonWidth,
        buttonHeight
    };
    
    // Màu xanh lá cho nút
    SDL_SetRenderDrawColor(gRenderer, 124, 180, 70, 255); 
    SDL_RenderFillRect(gRenderer, &newGameButtonRect); 

    // Vẽ chữ "New Game" lên nút
    SDL_Color buttonTextColor = {255, 255, 255, 255}; 
    SDL_Surface* newGameSurface = TTF_RenderText_Blended(gFontSmall, "New Game", buttonTextColor); 
    if (newGameSurface != NULL) {
        SDL_Texture* newGameTexture = SDL_CreateTextureFromSurface(gRenderer, newGameSurface);
        if (newGameTexture != NULL) {
            SDL_Rect newGameTextRect = {
                newGameButtonRect.x + (newGameButtonRect.w - newGameSurface->w) / 2,
                newGameButtonRect.y + (newGameButtonRect.h - newGameSurface->h) / 2,
                newGameSurface->w,
                newGameSurface->h
            };
            SDL_RenderCopy(gRenderer, newGameTexture, NULL, &newGameTextRect);
            SDL_DestroyTexture(newGameTexture);
        }
        SDL_FreeSurface(newGameSurface);
    }

    // Vẽ các ô số (có giá trị)
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            drawTile(j, i, board[i][j]);
        }
    }

    SDL_RenderPresent(gRenderer);
}

// Thêm một ô số mới (2 hoặc 4) vào vị trí ngẫu nhiên
void addNewTile() {
    std::vector<std::pair<int, int>> emptyTiles;
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            if (board[i][j] == 0) {
                emptyTiles.push_back({i, j});
            }
        }
    }
    if (!emptyTiles.empty()) {
        int pos = rand() % emptyTiles.size();
        int value = (rand() % 10 == 0) ? 4 : 2; 
        board[emptyTiles[pos].first][emptyTiles[pos].second] = value;
    }
}
void updateBestScore() {
    if (score > bestscore) { 
        bestscore = score; 
        saveBestScore(); 
    }
}
// Logic game
void resetGame() {
    updateBestScore();
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            board[i][j] = 0;
        }
    }
    score = 0;
    addNewTile();
    addNewTile();
}

bool canMove() {
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            if (board[i][j] == 0) return true; 
            if (i + 1 < GRID_SIZE && board[i][j] == board[i + 1][j]) return true; 
            if (j + 1 < GRID_SIZE && board[i][j] == board[i][j + 1]) return true; 
        }
    }
    return false;
}

// Xoay bảng 90 độ
void rotateBoard() {
    int temp[GRID_SIZE][GRID_SIZE];
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            temp[i][j] = board[GRID_SIZE - 1 - j][i];
        }
    }
    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            board[i][j] = temp[i][j];
        }
    }
}

// Di chuyển và gộp các ô sang trái
bool moveLeft() {
    bool moved = false;
    for (int i = 0; i < GRID_SIZE; ++i) {
        // Dồn số
        int current = 0;
        for (int j = 0; j < GRID_SIZE; ++j) {
            if (board[i][j] != 0) {
                if (current != j) {
                    board[i][current] = board[i][j];
                    board[i][j] = 0;
                    moved = true;
                }
                current++;
            }
        }
        // Gộp số
        for (int j = 0; j < GRID_SIZE - 1; ++j) {
            if (board[i][j] != 0 && board[i][j] == board[i][j + 1]) {
                board[i][j] *= 2;
                score += board[i][j];
                board[i][j + 1] = 0;
                moved = true;
                // Dồn lại sau khi gộp
                for (int k = j + 1; k < GRID_SIZE - 1; ++k) {
                    board[i][k] = board[i][k + 1];
                }
                board[i][GRID_SIZE - 1] = 0;
            }
        }
    }
    return moved;
}

// Hàm xử lý di chuyển tổng quát
bool handleMove(SDL_Keycode key) {
    bool moved = false;
    switch (key) {
        case SDLK_UP:
            rotateBoard();
            rotateBoard();
            rotateBoard();
            moved = moveLeft();
            rotateBoard();
            break;
        case SDLK_DOWN:
            rotateBoard();
            moved = moveLeft();
            rotateBoard();
            rotateBoard();
            rotateBoard();
            break;
        case SDLK_LEFT:
            moved = moveLeft();
            break;
        case SDLK_RIGHT:
            rotateBoard();
            rotateBoard();
            moved = moveLeft();
            rotateBoard();
            rotateBoard();
            break;
    }
    return moved;
}

// Hàm main
int main(int argc, char* args[]) {
    if (!init()) {
        std::cout << "Failed to initialize!" << std::endl;
        return -1;
    }
    SDL_Init(SDL_INIT_AUDIO);
    if(!khoitao()) return 1;
    phatnhac("music.wav");
    

    srand(time(0));
    loadBestScore();
    resetGame();

    bool quit = false;
    SDL_Event e;
    bool moved;

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
            }
            else if (e.type == SDL_MOUSEBUTTONDOWN) {
                if (e.button.button == SDL_BUTTON_LEFT && 
                    e.button.x >= newGameButtonRect.x &&
                    e.button.x <= newGameButtonRect.x + newGameButtonRect.w &&
                    e.button.y >= newGameButtonRect.y &&
                    e.button.y <= newGameButtonRect.y + newGameButtonRect.h) 
                {
                    resetGame(); 
                }
            }
            else if (e.type == SDL_KEYDOWN) { 
                if (e.key.keysym.sym == SDLK_r) { 
                    resetGame();
                } else {
                    moved = handleMove(e.key.keysym.sym);
                    if (moved) {
                        updateBestScore();
                        addNewTile();
                    }
                    if (!canMove()) {
                        // Xử lý thua game
                        updateBestScore();
                        showGameOver();
                        SDL_Delay(2000); 
                        resetGame();
                    }
                }
            }
        }
        drawBoard();
    }
    
    updateBestScore();
    dungnhac();
    close();
    return 0;
}