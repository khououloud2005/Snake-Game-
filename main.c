#define RAYGUI_IMPLEMENTATION //pour que la bibliothèque soit bien compilée.
#include <raylib.h> //La bibliothèque utilisée pour créer le jeu.
#include <stdlib.h> //Fournissent des fonctions utilitaires comme
#include <stdio.h> //Fournissent des fonctions utilitaires comme
#include <time.h> // Pour initialiser le générateur de nombres aléatoires
#include <raygui.h> // pour créer des boutons et menus.


#define WIDTH 20 //Pour definir la taille de la grille du jeu soit (20*20)
#define HEIGHT 20 //Pour definir la taille de la grille du jeu soit (20*20)
#define CELL_SIZE 25 // pour definir la taille d’une cellule soit 25 pixel
#define MAX_OBSTACLES 50 //Le nombre maximum des obstacles et 50

//pour gerer la musique de fond
Music bgMusic;
Sound eatSound;
Sound failSound;


typedef enum { INTRO, DIFFICULTY_SELECT, PLAYING, GAME_OVER } GameScreen; //Représente les différents écrans du jeu
typedef enum { EASY, MEDIUM, HARD } Difficulty; //représente les niveaux de difficulté du jeu.
GameScreen currentScreen = INTRO;
Difficulty currentDifficulty = MEDIUM;
int gameSpeed = 10;

// Représente une coordonnée (x, y) sur la grille.
typedef struct Point
{
    int x, y;
} Point;

// Structure de chaque segment du serpent (liste chaînée)
typedef struct SnakeSegment
{
    Point position;
    struct SnakeSegment *next;
} SnakeSegment;

// Structure du serpent
typedef struct
{
    SnakeSegment *head;
    SnakeSegment *tail; //premier et dernier segment
    int direction;
    int length; //longeur total
} Snake;

Snake snake;// elle représente le serpent entier dans le jeu
Point food;// représente la position actuelle du fruit à manger.
int score = 0;
int isSpecialFruit = 0;
int highScoreEasy = 0;
int highScoreMedium = 0;
int highScoreHard = 0;
int obstacleCount = 0;
Point obstacles[MAX_OBSTACLES];//Tableau qui contient les positions de tous les obstacles


void drawIntroScreen()
{
    ClearBackground(DARKGREEN);

    DrawText("WELCOME TO THE SNAKE GAME", 35,40, 25, RAYWHITE);
    DrawText("Conception of the Game:", 20, 100, 20, PINK);
    DrawText("You control a snake on a grid. ",5, 130, 20, LIGHTGRAY);
    DrawText("It grows when it eats fruits.", 5, 160, 20, LIGHTGRAY);
    DrawText("If it hits the wall or obstacles",5, 190, 20, LIGHTGRAY);
    DrawText(" The game is over.",80,220,20,BLACK);
    DrawText("Goal: Grow the longest snake possible!", 20, 250, 20, LIGHTGRAY);
    DrawText("How to Play:", 20, 290, 20, PINK);
    DrawText("Use arrow keys to move the Snake", 20, 320, 20, LIGHTGRAY);
    DrawText("Special fruit gives double growth!", 20, 360, 20, GOLD);
    DrawText("Press [ENTER] to start", 150, 400, 20, WHITE);

}


void AddSegmentToTail() // Ajoute un segment à la queue du serpent
{
    SnakeSegment *newSegment = malloc(sizeof(SnakeSegment)); //allocation pour un nouvel espace mémoire pour un segment
    newSegment->position = snake.tail->position; //On place ce nouveau segment exactement au même endroit que l’actuelle queue du serpent
    newSegment->next = NULL; //nouveau segment est place dans le queue donc il pointe vers null
    snake.tail->next = newSegment; //pour que l'anicien que se pointe vers nouveau segment
    snake.tail = newSegment;
    snake.length++;
}

void generateFood() // Génère la position du fruit, parfois spécial.
{
    food.x = rand() % WIDTH;//pour placer le fruit a une position horizontale aleatoire sur grille et % limite resultat
    food.y = rand() % HEIGHT;//rand donne nombre au hasard
    isSpecialFruit = rand() % 5 == 0; //rand()% donne un nombre entre 0 et 4 → donc 5 possibilités.
    //si le nombre egale 0 le fruit est special
}

void setup()//Réinitialise le serpent et les obstacles selon la difficulté
{

    SnakeSegment *seg = snake.head;
//pour supprimer l’ancien serpent de la mémoire quand on redémarre ou réinitialise le jeu
    while (seg != NULL)
    {
        SnakeSegment *prec = seg;
        seg = seg->next;
        free(prec);
    }

    snake.head = malloc(sizeof(SnakeSegment));
    snake.head->position = (Point) // placer serpent au centre de l'écran
    {
        WIDTH / 2, HEIGHT / 2
    };
    snake.head->next = NULL;
    snake.tail = snake.head;//pointe vers la même tête (car il n’a qu’un segment)
    snake.direction = 1;// la direction initiale du serpent
    snake.length = 1; //le serpent commence avec un seul segment.
    score = 0;
    generateFood();//placer le fruit quelque part dans l’aire de jeu
    switch (currentDifficulty) //nombre d’obstacles à générer.
    {
    case EASY:
        obstacleCount = 4;
        break;
    case MEDIUM:
        obstacleCount = 10;
        break;
    case HARD:
        obstacleCount = 15;
        break;
    }
    for (int i = 0; i < obstacleCount; i++)//position aleatoire des obstacles
    {
        obstacles[i].x = rand() % (WIDTH - 10) + 5;
        obstacles[i].y = rand() % (HEIGHT - 10) + 5; //servent à éviter les bords, ce qui pourrait empêcher le joueur de démarrer ou causer des bugs.
    } //rand() retourne un nombre aleatoire entier //%reduire le grand nombre

}

void input() //Gère la direction avec les touches clavier.
{
    if (IsKeyPressed(KEY_UP)) snake.direction = 0;
    else if (IsKeyPressed(KEY_RIGHT)) snake.direction = 1;
    else if (IsKeyPressed(KEY_DOWN)) snake.direction = 2;
    else if (IsKeyPressed(KEY_LEFT)) snake.direction = 3;
}

void logic() // Gère le déplacement, la croissance, et la suppression de queue.
{
    Point newHeadPos = snake.head->position; //prépare une nouvelle position pour la tête du serpent, avant de la déplace
    if (snake.direction == 0) newHeadPos.y--; //vers le haut
    else if (snake.direction == 1) newHeadPos.x++; //vers la droite
    else if (snake.direction == 2) newHeadPos.y++; //vers le bas
    else if (snake.direction == 3) newHeadPos.x--; // vers la gauche

    // Wrap
    if (newHeadPos.x < 0) newHeadPos.x = WIDTH - 1;//tete du serpent  réapparaît à droite
    if (newHeadPos.x >= WIDTH) newHeadPos.x = 0; //tete du serpent  réapparaît à gauche
    if (newHeadPos.y < 0) newHeadPos.y = HEIGHT - 1; //la tête va trop en haut (y < 0), elle réapparaît en bas
    if (newHeadPos.y >= HEIGHT) newHeadPos.y = 0;//si la tête descend trop bas , elle réapparaît en haut, en y = 0

    // Nouvelle tête
    SnakeSegment *newHead = malloc(sizeof(SnakeSegment));//allocation nouveau segment
    newHead->position = newHeadPos;//pour que la tete avance
    newHead->next = snake.head;//Le nouveau segment pointe vers l’ancienne tête du serpent.
    snake.head = newHead;
    snake.length++;

    // Mange fruit
    if (newHeadPos.x == food.x && newHeadPos.y == food.y)//si la position du tete du serpent exactement a la position du fruit
    {
        PlaySound(eatSound);
        score += isSpecialFruit ? 2 : 1;//on augmente le score 1 point si fruit normal 2 si special
        //operateur ternaire
        generateFood();
        if (isSpecialFruit) AddSegmentToTail();
    }
    else
    {
        // Supprimer la queue
        SnakeSegment *p= snake.head;
        while (p->next && p->next != snake.tail) p = p->next;
        free(snake.tail);
        p->next = NULL;
        snake.tail = p;
        snake.length--;
    }
}

int collision() //Vérifie les collisions avec soi-même ou obstacles.
{
    SnakeSegment *seg = snake.head->next;
    while (seg != NULL)
    {
        //si  la tête a la même position que n’importe quel segment du corps donc il s'est mordu
        if (seg->position.x == snake.head->position.x && seg->position.y == snake.head->position.y)
            return 1; // il y a une collision
        seg = seg->next;
    }

    for (int i = 0; i < obstacleCount; i++)
    {
        if (obstacles[i].x == snake.head->position.x && obstacles[i].y == snake.head->position.y)
            return 1;
    }

    return 0;
}


void drawGame()
{
    ClearBackground(BLACK);

    for (int i = 0; i <= WIDTH; i++)
        DrawLine(i * CELL_SIZE, 0, i * CELL_SIZE, HEIGHT * CELL_SIZE, DARKGRAY);
    for (int i = 0; i <= HEIGHT; i++)
        DrawLine(0, i * CELL_SIZE, WIDTH * CELL_SIZE, i * CELL_SIZE, DARKGRAY);

    // Serpent
    SnakeSegment *seg = snake.head;
    bool isHead = true; // c'est  pour changer uniquement le couleur du tete du serpent
    while (seg != NULL)
    {
        DrawRectangle(seg->position.x * CELL_SIZE, seg->position.y * CELL_SIZE, CELL_SIZE, CELL_SIZE, isHead ? GREEN : LIME);
        isHead = false;// les segments suivants ne sont plus la tête, donc ils seront dessinés en LIME.
        seg = seg->next;
    }

    // Fruit
    DrawRectangle(food.x * CELL_SIZE, food.y * CELL_SIZE, CELL_SIZE, CELL_SIZE, isSpecialFruit ? GOLD : RED);
    //si le fruit est special alors couleur gold si non couleur rouge


    //obstacles
    for (int i = 0; i < obstacleCount; i++)
    {
        DrawRectangle(obstacles[i].x * CELL_SIZE, obstacles[i].y * CELL_SIZE, CELL_SIZE, CELL_SIZE, GRAY);
    }
    // Score
    DrawText(TextFormat("Score: %d", score), 10, HEIGHT * CELL_SIZE + 10, 20, WHITE);
    int currentHigh = (currentDifficulty == EASY) ? highScoreEasy :
                      (currentDifficulty == MEDIUM) ? highScoreMedium : highScoreHard;

    DrawText(TextFormat("High Score: %d", currentHigh), 150, HEIGHT * CELL_SIZE + 10, 20, YELLOW);

}
void loadHighScores()
{
    FILE *file;

    file = fopen("highscore_easy.txt", "r");//fopen ouvrir un fichier ,r:lecture uniquement
    if (file) //file ≠ NULL
    {
        fscanf(file, "%d", &highScoreEasy);
        fclose(file);//pour fermer le fichier une fois on a terminer de lire
    }

    file = fopen("highscore_medium.txt", "r");
    if (file)
    {
        fscanf(file, "%d", &highScoreMedium);
        fclose(file);
    }

    file = fopen("highscore_hard.txt", "r");
    if (file)
    {
        fscanf(file, "%d", &highScoreHard);
        fclose(file);
    }
}

void saveHighScore()
{
    FILE *file;
    if (currentDifficulty == EASY && score > highScoreEasy)
    {
        printf("New Easy High Score: %d\n", score);
        file = fopen("highscore_easy.txt", "w");//w:mode ecriture
        if (file)
        {
            fprintf(file, "%d", score);
            fclose(file);
            highScoreEasy = score;
        }
        else if (currentDifficulty == MEDIUM && score > highScoreMedium)
        {
            printf("New Medium High Score: %d\n", score);
            file = fopen("highscore_medium.txt", "w");
            if (file)
            {
                fprintf(file, "%d", score);
                fclose(file);
                highScoreMedium = score;

            }
        }
        else if (currentDifficulty == HARD && score > highScoreHard)
        {
            printf("New Hard High Score: %d\n", score);
            file = fopen("highscore_hard.txt", "w");
            if (file)
            {
                fprintf(file, "%d", score);
                fclose(file);
                highScoreHard = score;
            }
        }
    }
}

int main()
{
    InitWindow(WIDTH * CELL_SIZE, HEIGHT * CELL_SIZE + 40, "Snake Game - Raylib Edition"); //contorler le taille du grille
    SetTargetFPS(10);

    InitAudioDevice();
    bgMusic = LoadMusicStream("Music.wav.wav");//musique de l'interface
    eatSound = LoadSound("eat_fixed.wav");//lorsque le serpent mange le fruit
    failSound = LoadSound("fail_fixed.wav");//lorsque le joueur a perdu
    PlayMusicStream(bgMusic);//pour commencer  musique de l'interface
    SetMusicVolume(bgMusic, 0.6f);  // Optional: volume control
    SetSoundVolume(eatSound, 1.0f);
    SetSoundVolume(failSound, 1.0f);

    SetTargetFPS(gameSpeed);//controler vitesse d'execution du jeu
    srand(time(NULL)); //gere des nombres aleatoires des fruits
    loadHighScores();

    while (!WindowShouldClose()) //tant que la fenêtre est ouverte, le jeu continue de tourner.
    {
        UpdateMusicStream(bgMusic);
        BeginDrawing();


        switch (currentScreen) //Affiche l’écran actuel (INTRO, DIFFICULTY_SELECT, PLAYING ou GAME_OVER)
        {
        case INTRO:
            drawIntroScreen();
            if (IsKeyPressed(KEY_ENTER)) currentScreen = DIFFICULTY_SELECT;
            break;

        case DIFFICULTY_SELECT: //Affiche les 3 boutons de difficulté.
            ClearBackground(BLACK);
            DrawText("Choose Difficulty", 100, 100, 30, WHITE);

            if (GuiButton((Rectangle)
        {
            100, 160, 200, 40
        }, "Easy"))
            {
                currentDifficulty = EASY;
                gameSpeed = 6;
                currentScreen=PLAYING;
                setup();
            }
            if (GuiButton((Rectangle) // pour afficher un bouton cliquable à l’écran.
        {
            100, 220, 200, 40
        }, "Medium"))
            {
                currentDifficulty = MEDIUM;
                gameSpeed = 10;
                currentScreen=PLAYING;
                setup();
            }
            if (GuiButton((Rectangle)
        {
            100, 280, 200, 40
        }, "Hard"))
            {
                currentDifficulty = HARD;
                gameSpeed = 14;
                currentScreen=PLAYING;
                setup();
            }

            break;

        case PLAYING:
            SetTargetFPS(gameSpeed);
            input();
            logic();
            if (collision())
            {
                PlaySound(failSound);
                saveHighScore();
                currentScreen = GAME_OVER;
            }
            drawGame();
            break;

        case GAME_OVER:
            ClearBackground(BLACK);
            DrawText("Game Over!", 150, 200, 40, RED);
            DrawText(TextFormat("Your Score: %d", score), 150, 260, 20, WHITE);
            DrawText("Press [ENTER] to Restart", 150, 320, 20, GRAY);
            if (IsKeyPressed(KEY_ENTER)) currentScreen = INTRO;
            break;
        }

        EndDrawing();
    }



    UnloadSound(eatSound);
    UnloadSound(failSound);
    UnloadMusicStream(bgMusic);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

