#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAXN 1000
#define MAXCELLS (MAXN * MAXN)
#define CONSOLE_MAX 30 /* до этого размера рисуем таблицу в консоли */

static const int dx[8] = {3, -3, 0, 0, 2, 2, -2, -2};
static const int dy[8] = {0, 0, 3, -3, 2, -2, 2, -2};

static int n;
static int board[MAXN][MAXN];
static int best[MAXN][MAXN];
static int bestLen = 0;

/* стек поиска вместо рекурсии */
static short px[MAXCELLS], py[MAXCELLS];
static unsigned char ord[MAXCELLS][8]; /* порядок обхода ходов на каждом уровне */
static unsigned char cnt[MAXCELLS];    /* сколько ходов доступно */
static unsigned char pos[MAXCELLS];    /* какой по счёту ход пробуем */

static long long nodes = 0;
static const long long LIMIT = 50000000LL; /* лимит шагов перебора */
static int aborted = 0, foundFull = 0;

static int inside(int x, int y)
{
    return x >= 0 && x < n && y >= 0 && y < n;
}

/* сколько свободных клеток доступно из (x, y) */
static int degree(int x, int y)
{
    int c = 0;
    for (int k = 0; k < 8; k++)
    {
        int nx = x + dx[k], ny = y + dy[k];
        if (inside(nx, ny) && board[nx][ny] == 0)
            c++;
    }
    return c;
}

/* заполняет список ходов для уровня lvl, сортирует по правилу Варнсдорфа */
static void expand(int lvl)
{
    int x = px[lvl], y = py[lvl];
    int ks[8], ds[8], m = 0;

    for (int k = 0; k < 8; k++)
    {
        int nx = x + dx[k], ny = y + dy[k];
        if (inside(nx, ny) && board[nx][ny] == 0)
        {
            ks[m] = k;
            ds[m] = degree(nx, ny);
            m++;
        }
    }
    for (int i = 1; i < m; i++)
    {
        int tk = ks[i], td = ds[i], j = i - 1;
        while (j >= 0 && ds[j] > td)
        {
            ks[j + 1] = ks[j];
            ds[j + 1] = ds[j];
            j--;
        }
        ks[j + 1] = tk;
        ds[j + 1] = td;
    }
    for (int i = 0; i < m; i++)
        ord[lvl][i] = (unsigned char)ks[i];
    cnt[lvl] = (unsigned char)m;
    pos[lvl] = 0;
}

static void saveIfBest(int step)
{
    if (step > bestLen)
    {
        bestLen = step;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                best[i][j] = board[i][j];
    }
}

static void search(int sx, int sy)
{
    int step = 1; /* сколько клеток уже заполнено */
    board[sx][sy] = 1;
    px[0] = (short)sx;
    py[0] = (short)sy;
    expand(0);

    for (;;)
    {
        int lvl = step - 1;

        if (step == n * n)
        {
            foundFull = 1;
            break;
        }

        if (pos[lvl] < cnt[lvl])
        {
            int k = ord[lvl][pos[lvl]++];
            int nx = px[lvl] + dx[k], ny = py[lvl] + dy[k];

            if (++nodes > LIMIT)
            {
                aborted = 1;
                break;
            }

            board[nx][ny] = step + 1;
            px[step] = (short)nx;
            py[step] = (short)ny;
            step++;
            expand(step - 1);
        }
        else
        {
            /* тупик: запоминаем лучший результат и откатываемся */
            saveIfBest(step);
            board[px[lvl]][py[lvl]] = 0;
            step--;
            if (step == 0)
                break;
        }
    }
    saveIfBest(step);
}

static int digits(int v)
{
    int d = 0;
    while (v > 0)
    {
        d++;
        v /= 10;
    }
    return d;
}

static void printLine(int w)
{
    for (int j = 0; j < n; j++)
    {
        printf("+");
        for (int k = 0; k < w + 2; k++)
            printf("-");
    }
    printf("+\n");
}

static void printBoard(void)
{
    int w = digits(n * n);
    printLine(w);
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (best[i][j] == 0)
                printf("| %*s ", w, ".");
            else
                printf("| %*d ", w, best[i][j]);
        }
        printf("|\n");
        printLine(w);
    }
}

static int writeBoardToFile(const char *name)
{
    FILE *f = fopen(name, "w");
    if (!f)
        return 0;
    int w = digits(n * n);
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (best[i][j] == 0)
                fprintf(f, "%*s ", w, ".");
            else
                fprintf(f, "%*d ", w, best[i][j]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
    return 1;
}

int main(void)
{
    int sx, sy;

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    printf("Размер поля n (1..%d): ", MAXN);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAXN)
    {
        printf("Неверный размер поля.\n");
        return 1;
    }
    printf("Стартовая клетка (строка столбец, от 1 до %d): ", n);
    if (scanf("%d %d", &sx, &sy) != 2 || sx < 1 || sx > n || sy < 1 || sy > n)
    {
        printf("Неверные координаты.\n");
        return 1;
    }
    sx--;
    sy--;

    search(sx, sy);

    printf("\n");
    if (foundFull)
    {
        printf("Таблица заполнена полностью (1..%d).\n", n * n);
    }
    else
    {
        printf("Полное заполнение %s.\n",
               aborted ? "не найдено за лимит перебора" : "невозможно");
        printf("Максимальное найденное заполнение: %d из %d клеток%s\n",
               bestLen, n * n,
               aborted ? " (оптимальность не доказана)" : " (это точный максимум)");
    }
    printf("\n");

    if (n <= CONSOLE_MAX)
    {
        printBoard();
    }
    else if (writeBoardToFile("result.txt"))
    {
        printf("Поле большое, таблица сохранена в файл result.txt\n");
    }
    else
    {
        printf("Не удалось создать файл result.txt\n");
    }
    return 0;
}