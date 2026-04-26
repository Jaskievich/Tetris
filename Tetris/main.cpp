#include <iostream>
#include <windows.h>
#include <conio.h>
#include <vector>
#include <array>
#include <random>
#include <thread>
#include <atomic>
#include <mutex>
using namespace std;

class ConsoleGraphics {
private:
    HANDLE hConsole;
    int width, height;
    vector<vector<char>> buffer;
    vector<vector<char>> backBuffer;

public:
    ConsoleGraphics(int w, int h) : width(w), height(h) {
        hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        buffer.resize(height, vector<char>(width, ' '));

        // Скрываем курсор
        CONSOLE_CURSOR_INFO cursorInfo;
        GetConsoleCursorInfo(hConsole, &cursorInfo);
        cursorInfo.bVisible = false;
        SetConsoleCursorInfo(hConsole, &cursorInfo);

        // Очищаем консоль
        system("cls");
    }

    void clear() {
        for (int y0 = 0; y0 < height; y0++) {
            for (int x0 = 0; x0 < width; x0++) {
                buffer[y0][x0] = ' ';
            }
        }
    }


    void drawRect(int x0, int y0, int w, int h, char fillChar = '#', bool filled = true) {
        const int _h = y0 + h <= height ? y0 + h : y0 + h - height;
        const int _w = x0 + w <= width ? x0 + w : x0 + w - width;
        for (int i = y0;  i < _h  ; i++) {
            for (int j = x0;  j < _w ; j++) {
                    if (filled || i == 0 || i == h - 1 || j == 0 || j == w - 1) {
                        buffer[i][j] = fillChar;
                    }
                
            }
        }
    }

    void drawRect(const vector<vector<int>> &model, char fillChar = '#') {
        if (model.size() == 0) return;
        const int _h = model.size() <= height ? model.size() : model.size() - height;       
        const int _w = model[0].size() <= width ? model[0].size() : model[0].size() - width;
        for (int i = 0; i < _h; i++) {
            for (int j = 0; j < _w; j++) {
                if ( model[i][j] > 0) {
                    buffer[i][j+1] = fillChar;
                }

            }
        }
    }

    void render() {
        for (int y0 = 0; y0 < height; y0++) {
            COORD coord = { 0, (SHORT)y0 };
            SetConsoleCursorPosition(hConsole, coord);
            for (int x0 = 0; x0 < width; x0++) {
                std::cout << buffer[y0][x0];
            }
        }
    }

    void setColor(int color) {
        SetConsoleTextAttribute(hConsole, color);
    }
};


/* Модели игры ----------- */

enum StateCell
{
    Empty = 0,
    Move = 1,
    Fixed = 2
};

constexpr short SIZE_TETR_ITEM = 3;
static constexpr array<array<array<short, SIZE_TETR_ITEM>, SIZE_TETR_ITEM>, 7> ARR_ITEM_TETR =
{ {
        // I - палка из 3 блоков
        {{
            {0,0,0},
            {1,1,1},
            {0,0,0}
        }},

    // O - квадрат 2x2 (обрезанный под 3x3)
    {{
        {0,0,0},
        {0,1,1},
        {0,1,1}
    }},

    // T - Т-образная
    {{
        {0,1,0},
        {1,1,1},
        {0,0,0}
    }},

    // L - Г-образная
    {{
        {1,0,0},
        {1,1,1},
        {0,0,0}
    }},

    // J - зеркальная L
    {{
        {0,0,1},
        {1,1,1},
        {0,0,0}
    }},

    // S - змейка
    {{
        {0,1,1},
        {1,1,0},
        {0,0,0}
    }},

    // Z - зеркальная змейка
    {{
        {1,1,0},
        {0,1,1},
        {0,0,0}
    }}
} };

struct TetrisItem
{
public:
 
    void SetArrayItem(const array<array<short, SIZE_TETR_ITEM>, SIZE_TETR_ITEM>& _item, int _x = 0, int _y = 0)
    {
        item = _item;
        y0 = _y;
        x0 = _x;
    }

    void Rotate() 
    {
        array<array<short, SIZE_TETR_ITEM>, SIZE_TETR_ITEM> _item = item;
        for (int i = 0; i < SIZE_TETR_ITEM; ++i)
            for (int j = 0; j < SIZE_TETR_ITEM; ++j)
                item[j][SIZE_TETR_ITEM - i - 1] = _item[i][j];
    }

    bool IsNotNullCol(int c) {
        if (c >= 0 && c < SIZE_TETR_ITEM) {
            for (int j = 0; j < SIZE_TETR_ITEM; ++j)
                if (item[j][c] != StateCell::Empty) return true;
        }
        return false;
    }

    array<array<short, SIZE_TETR_ITEM>, SIZE_TETR_ITEM> item;

    int x0, y0; // глобальные координаты левого верхнего угла элемента
};

class GameManager
{
public:
    GameManager(int w, int h): gen(rd()) {
        fieldGame.resize(h - 1, vector<int>(w - 2, 0));

        uniform_int_distribution<int> dist(0, 6);
        currTetrisItem.SetArrayItem(ARR_ITEM_TETR[dist(gen)], w/2 - 1, 0);
     //   currTetrisItem.SetArrayItem(ARR_ITEM_TETR[1], w / 2 - 1, 0);
    
     //   FillArrItem(StateCell::Move);
    }

   const vector<vector<int>> &GetFieldGame() const  {
  
        return fieldGame;
   }

   bool IsFillField() {
       for (int x = 0; x < fieldGame[0].size(); ++x)
           if (fieldGame[1][x] == StateCell::Fixed) return true;
       return false;
   }

   void FillModel() {

       //// Очистить предыдущее элемент
       //FillArrItem(StateCell::Empty);
       //// Увеличить на единицу позицую y падающего объекта
       //currTetrisItem.y0++;
       // Проверить коснулся ли объект других объектов   
       if (CheckCollision()) {
           // Если коснулся, то проверяем можно ли убрать заполненные ряды.
           // Если ряды убираются, то перемещаем выше стоящие элементы до сопркосновения , 
           // до тех пор пока не останется вышестоящих элементов. 
           // Далее выбираем следующий объект .
           FillArrItem(StateCell::Fixed);
           RemoveFillRows();
           uniform_int_distribution<int> dist(0, 6);
           int w = fieldGame[0].size(); 
           currTetrisItem.SetArrayItem(ARR_ITEM_TETR[dist(gen)], w / 2 - 1, 0);
       }
       else   FillArrItem(StateCell::Move);

   }

   void NextStep()
   {
       // Очистить предыдущее элемент
       FillArrItem(StateCell::Empty);
       // Увеличить на единицу позицую y падающего объекта
       currTetrisItem.y0++;
   }


   void ProcessInput() {
       while (_kbhit()) {
           int ch = _getch();

           if (ch == 224) {            
               ch = _getch();
               switch (ch) {
               case 72:
                   RotateItem();
                   break;
               case 75: 
                    MoveLeft();
                     break;
               case 77:
                   MoveRight();
                    break;
               case 80:
                   MoveDownFast();
                   break;
              
               }
           }
       }
   }
   
private:


    void MoveLeft() {
        int x0 = currTetrisItem.x0 - 1;    
        if (x0 < 0) {
            int i = -1 * currTetrisItem.x0;
            if (currTetrisItem.IsNotNullCol(i))
                return;
        }
        FillArrItem(StateCell::Empty);
        currTetrisItem.x0--;
        FillArrItem(StateCell::Move);
    }

    void MoveRight() {
        int w = fieldGame[0].size();
        if (currTetrisItem.x0 + SIZE_TETR_ITEM >= w) {
            int i =  w - 1 - currTetrisItem.x0;
            if (currTetrisItem.IsNotNullCol(i))
                return;
        }
        FillArrItem(StateCell::Empty);
        currTetrisItem.x0++;
        FillArrItem(StateCell::Move);
    }
    // Вниз - мгновенное падение
    void MoveDownFast() {
        while (!CheckCollision()) {
            FillArrItem(StateCell::Empty);
            currTetrisItem.y0++;
            FillArrItem(StateCell::Move);
        }
    }

    void RotateItem() {
        FillArrItem(StateCell::Empty);
        currTetrisItem.Rotate();
        FillArrItem(StateCell::Move);
    }

    bool CheckCollision() {
        // Проверяем столкновение со дном
     /*   if (currTetrisItem.y0 + currTetrisItem.yd + 1 >= (int)fieldGame.size())
            return true;*/

        // Проверяем столкновение с другими блоками
        for (int i = 0; i < SIZE_TETR_ITEM; i++) {
            for (int j = 0; j < SIZE_TETR_ITEM; j++) {
                if (currTetrisItem.item[i][j] == StateCell::Move) {
                    int newX = currTetrisItem.x0 + j;
                    int newY = currTetrisItem.y0 + i + 1; // +1 для следующей позиции
                    if (newY >= (int)fieldGame.size()) return true;
                    if (newY >= 0 && newY < (int)fieldGame.size() &&
                        newX >= 0 && newX < (int)fieldGame[0].size()) {
                        if (fieldGame[newY][newX] == StateCell::Fixed)
                            return true;
                    }
                }
            }
        }
        return false;
    }

    void RemoveFillRows() {
        int h = fieldGame.size();
        int w = fieldGame[0].size();
        int y = h - 1;
        while(   y >= 0 ) {
            int countFixedCell = 0;
            for (int x = 1; x < w; ++x) {
                if (fieldGame[y][x] == StateCell::Fixed) countFixedCell++;
            }
            if (countFixedCell == 0) break;
            if (countFixedCell == w - 1) {
                int i = y , countNotEmptyCell = 0;
                while (i > 0) {
                    countNotEmptyCell = 0;
                    for (int x = 1; x < w; ++x) {
                        if (fieldGame[i - 1][x] != StateCell::Empty) countNotEmptyCell++;
                        fieldGame[i][x] = fieldGame[i - 1][x];
                    }
                    if (countNotEmptyCell == 0) break;
                    i--;
                }
            }
            else  y--;
        }
    }


    void FillArrItem(StateCell value) {
        for (int i = 0; i < SIZE_TETR_ITEM; i++) {
            for (int j = 0; j < SIZE_TETR_ITEM; j++) {
                if (currTetrisItem.item[i][j] == StateCell::Move) {
                    int x = currTetrisItem.x0 + j;
                    int y = currTetrisItem.y0 + i;

                    if (x >= 0 && x < (int)fieldGame[0].size() &&
                        y >= 0 && y < (int)fieldGame.size()) {
                        if (fieldGame[y][x] != StateCell::Fixed) {
                            fieldGame[y][x] = value;
                        }
                    }
                }
            }
        }
    }  

private:

    vector<vector<int>> fieldGame;

    TetrisItem          currTetrisItem;

    random_device rd;
    mt19937 gen;

};



int main() {
    const int width = 24;
    const int height = 25;

    ConsoleGraphics gfx(width, height);

    GameManager gameManager(width, height);

    const int frameDelay = 512;
    chrono::steady_clock::time_point lastFallTime;
    const int fallDelay = 500; // миллисекунд на падение

    while(true) {
        auto frameStart = chrono::steady_clock::now();
       

        gameManager.ProcessInput();
        gameManager.FillModel();
        // Границы поля
        gfx.clear();
        gfx.drawRect(0, 0, width, height, '#', false);
        gfx.drawRect(gameManager.GetFieldGame());

        gfx.render();

        if (gameManager.IsFillField()) break;

         // Контроль FPS
        auto frameEnd = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(frameEnd - lastFallTime).count();
        if (elapsed >= fallDelay)
            gameManager.NextStep();
        auto frameTime = chrono::duration_cast<chrono::milliseconds>(frameEnd - frameStart).count();  
        if (frameTime < frameDelay) {
           
            Sleep(frameDelay - frameTime);
        }
    }

    gfx.setColor(7);
    std::cout << "\nИгра закончена!" << endl;
    system("pause");
    return 0;
}

