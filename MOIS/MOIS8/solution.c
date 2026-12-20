#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif
#define MAXN 30

static const int dx[8] = {3, -3, 0, 0, 2, 2, -2, -2};
static const int dy[8] = {0, 0, 3, -3, 2, -2, 2, -2};

int n;
int board[MAXN][MAXN];
int best[MAXN][MAXN];
int bestLen = 0;
long long nodes = 0;
const long long LIMIT = 50000000LL; /* лимит шагов перебора */
int aborted = 0, foundFull = 0;

int inside(int x, int y)
{
    return x >= 0 && x < n && y >= 0 && y < n;
}

/* сколько свободных клеток доступно из (x, y) */
int degree(int x, int y)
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

void dfs(int x, int y, int step)
{
    if (foundFull || aborted)
        return;
    if (++nodes > LIMIT)
    {
        aborted = 1;
        return;
    }

    if (step > bestLen)
    {
        bestLen = step;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                best[i][j] = board[i][j];
    }
    if (step == n * n)
    {
        foundFull = 1;
        return;
    }

    /* собираем кандидатов и сортируем по числу выходов */
    int cx[8], cy[8], cd[8], m = 0;
    for (int k = 0; k < 8; k++)
    {
        int nx = x + dx[k], ny = y + dy[k];
        if (inside(nx, ny) && board[nx][ny] == 0)
        {
            cx[m] = nx;
            cy[m] = ny;
            cd[m] = degree(nx, ny);
            m++;
        }
    }
    for (int i = 1; i < m; i++)
    {
        int tx = cx[i], ty = cy[i], td = cd[i], j = i - 1;
        while (j >= 0 && cd[j] > td)
        {
            cx[j + 1] = cx[j];
            cy[j + 1] = cy[j];
            cd[j + 1] = cd[j];
            j--;
        }
        cx[j + 1] = tx;
        cy[j + 1] = ty;
        cd[j + 1] = td;
    }

    for (int i = 0; i < m; i++)
    {
        board[cx[i]][cy[i]] = step + 1;
        dfs(cx[i], cy[i], step + 1);
        if (foundFull || aborted)
            return;
        board[cx[i]][cy[i]] = 0;
    }
}

int digits(int v)
{
    int d = 0;
    while (v > 0)
    {
        d++;
        v /= 10;
    }
    return d;
}

void printLine(int w)
{
    for (int j = 0; j < n; j++)
    {
        printf("+");
        for (int k = 0; k < w + 2; k++)
            printf("-");
    }
    printf("+\n");
}

void printBoard(int b[MAXN][MAXN])
{
    int w = digits(n * n);
    printLine(w);
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (b[i][j] == 0)
                printf("| %*s ", w, ".");
            else
                printf("| %*d ", w, b[i][j]);
        }
        printf("|\n");
        printLine(w);
    }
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

    board[sx][sy] = 1;
    dfs(sx, sy, 1);

    printf("\n");
    if (foundFull)
    {
        printf("Таблица заполнена полностью (1..%d):\n\n", n * n);
    }
    else
    {
        printf("Полное заполнение %s.\n", aborted ? "не найдено за лимит перебора" : "невозможно");
        printf("Максимальное найденное заполнение: %d из %d клеток%s\n\n",
               bestLen, n * n,
               aborted ? " (оптимальность не доказана)" : " (это точный максимум)");
    }
    printBoard(best);
    return 0;
}