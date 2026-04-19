#include <iostream>
#include <fstream>
#include <string>
#include<ctime>
#include "raylib.h"
using namespace std;

// DATA STRUCTURES
struct Recipe {
    string title;
    string ingredients[10];
    int ingredientCount;
    string instructions;
};

// GLOBAL STORAGE 
Recipe recipes[20];
int recipeCount = 0;


// BACKGROUND 
Texture2D background;


// AUDIO 
Music bgMusic;
Sound clickSound;
bool musicEnabled = true;
bool sfxEnabled = true;


//  SUBSTITUTIONS
const int MAX_SUBS = 20;
string subIngredients[MAX_SUBS];
string subValues[MAX_SUBS];
int subCount = 0;
string searchText = "";
bool isTypingSearch = false;

//  UNIT CONVERTER 
int selectedUnit = -1;
string unitInput = "";
bool typingUnitValue = false;
float convertedValue = 0.0f;

//  KITCHEN TIPS 
const int TIP_COUNT = 6;

const char* kitchenTips[TIP_COUNT] = {
    "Read the full recipe before you start cooking.",
    "Prep all ingredients beforehand to save time.",
    "Keep your knives sharp for safer cutting.",
    "Taste as you cook and adjust seasoning.",
    "Clean as you go to avoid a mess later.",
    "Let meat rest after cooking to keep it juicy."
};

int tipOfTheDay = 0;

//  SCREEN ENUM 
enum Screen {
    MAIN_MENU = -1,   
    MANAGE_RECIPES = 0,
    SUBSTITUTIONS = 1,
    UNIT_CONVERTER = 2,
    TIPS = 3,
    ANALYTICS = 4    
};

//  FADE TRANSITION 
bool isTransitioning = false;
bool fadeOut = true;
float fadeAlpha = 0.0f;
float fadeSpeed = 800.0f;   //  (pixels per second)
Screen currentScreen = MAIN_MENU;
Screen nextScreen = MAIN_MENU;

//  INPUT 
bool isTyping = false;
int inputMode = 0; // 0: none, 1: title, 2: ingredient, 3: instructions
string textBuffer = "";
int selectedRecipe = -1;
int selectedSub = -1;

// MOUSE 
Vector2 mouse;

// FUNCTIONS 
void DrawWrappedText(const string& text, int x, int y, int fontSize, int boxWidth, Color color);
void LoadSubstitutions();
void LoadDefaultRecipes();
void SaveRecipes();
void LoadRecipes();
void DrawIcon(int x, int y, Color c);
void StartScreenTransition(Screen targetScreen);
void UpdateFade(float deltaTime);
void SaveAnalytics();
void LoadAnalytics();

const int UNIT_COUNT = 10;

const char* unitNames[UNIT_COUNT] = {
    "Cups to ml",
    "ml to Cups",
    "Tablespoons to ml",
    "ml to Tablespoons",
    "Teaspoons to ml",
    "ml to Teaspoons",
    "Grams to ounces",
    "Ounces to grams",
    "Liters to ml",
    "ml to Liters"
};

float unitFactors[UNIT_COUNT] = {
    240.0f,        // Cups -> ml
    1.0f / 240.0f, // ml -> Cups
    15.0f,         // Tbsp -> ml
    1.0f / 15.0f,  // ml -> Tbsp
    5.0f,          // Tsp -> ml
    1.0f / 5.0f,   // ml -> Tsp
    0.035f,        // Grams -> oz
    28.35f,        // Ounces -> grams
    1000.0f,       // Liters -> ml
    1.0f / 1000.0f // ml -> Liters
};

// -------------------- ANALYTICS --------------------
struct Analytics {
    int screenVisits[4];    
    int unitUsage[UNIT_COUNT];
    int subUsage[MAX_SUBS];
    int tipsViewed;
    int recipeViews[20];
};

Analytics analytics = {};
/*int ScreenToAnalyticsIndex(Screen s)
{
    switch (s)
    {
    case MANAGE_RECIPES: return 0;
    case SUBSTITUTIONS:  return 1;
    case UNIT_CONVERTER: return 2;
    case TIPS:           return 3;
    default: return -1;  
    }
}
*/




// -------------------- MAIN --------------------
int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(900, 600, "PanPal - Kitchen Assistant");
    SetTargetFPS(60);
    srand(time(NULL));

    InitAudioDevice();
    bgMusic = LoadMusicStream("bg_music.mp3");
    bgMusic.looping = true;
    PlayMusicStream(bgMusic);
    clickSound = LoadSound("click.mp3");
    //hoverSound = LoadSound("hover.wav"); 

   
    tipOfTheDay = rand() % TIP_COUNT;

    background = LoadTexture("bg_main_0.png");
    


    LoadRecipes();
    LoadSubstitutions();
    LoadAnalytics();

    // Colors
    Color bg = { 255, 250, 240, 255 };
    Color btn = { 120, 180, 160, 255 };
    Color hover = { 255, 200, 160, 255 };
    Color textColor = DARKGRAY;
    Color accent = { 100, 160, 140, 255 };
    Color whiteBox = { 255, 255, 255, 255 };
    Color iconColor = { 255, 165, 100, 255 };


    while (!WindowShouldClose()) {
        UpdateMusicStream(bgMusic);
        UpdateFade(GetFrameTime());

        mouse = GetMousePosition();
        BeginDrawing();
        ClearBackground(bg);              
        Rectangle src = { 0, 0, (float)background.width, (float)background.height };
        Rectangle dst = { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() };

        DrawTexturePro(background, src, dst, { 0, 0 }, 0.0f, WHITE);

        // ===== MAIN MENU =====
        if (currentScreen == MAIN_MENU) {
            int screenWidth = 800;
            int screenHeight = 600;

            // ---- TITLE & SUBTITLE  ----
            const char* titleText = "PanPal";
            int titleFontSize = 42;
            int titleWidth = MeasureText(titleText, titleFontSize);
            int titleX = (GetScreenWidth() - titleWidth) / 2;
            int titleY = 30;

            DrawRectangleRounded(
                { (float)(titleX - 14), (float)titleY, (float)(titleWidth + 28), 52 },
                0.3f, 8, Color{ 255,255,255,170 }
            );
            DrawText(titleText, titleX, titleY + 6, titleFontSize, btn);

            // Subtitle
            const char* subText = "Your Smart Kitchen Companion";
            int subFontSize = 18;
            int subWidth = MeasureText(subText, subFontSize);
            int subX = (GetScreenWidth() - subWidth) / 2;
            int subY = titleY + 58;

            DrawRectangleRounded(
                { (float)(subX - 14), (float)subY, (float)(subWidth + 28), 32 },
                0.3f, 8, Color{ 255,255,255,160 }
            );
            DrawText(subText, subX, subY + 7, subFontSize, textColor);

            // ===== AUDIO TOGGLE BUTTON =====
            float btnSize = 60.0f; // slightly bigger square
            Rectangle audioBtn = { GetScreenWidth() - btnSize - 20, 20, btnSize, btnSize }; // top-right
            bool audioHover = CheckCollisionPointRec(mouse, audioBtn);

            // Draw button background
            DrawRectangleRounded(audioBtn, 0.3f, 6, audioHover ? hover : btn);

            // Draw two-line text centered
            const char* line1 = "Music";
            const char* line2 = musicEnabled ? "ON" : "OFF";

            // Measure text sizes
            int line1W = MeasureText(line1, 14);
            int line2W = MeasureText(line2, 14);
            int lineHeight = 14;

            // X positions for centering
            int line1X = audioBtn.x + (btnSize - line1W) / 2;
            int line2X = audioBtn.x + (btnSize - line2W) / 2;

            // Y positions for two lines
            int line1Y = audioBtn.y + (btnSize / 2) - lineHeight; // first line slightly above center
            int line2Y = audioBtn.y + (btnSize / 2);              // second line below

            DrawText(line1, line1X, line1Y, 14, DARKGRAY);
            DrawText(line2, line2X, line2Y, 14, DARKGRAY);

            // Handle click
            if (audioHover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                musicEnabled = !musicEnabled;
                sfxEnabled = !sfxEnabled;

                if (musicEnabled)
                    ResumeMusicStream(bgMusic);
                else
                    PauseMusicStream(bgMusic);

                if (sfxEnabled)
                    PlaySound(clickSound);
            }



            // Buttons (keep your existing loop)
            const char* labels[6] = { "MANAGE RECIPES","INGREDIENT SUBSTITUTIONS","UNIT CONVERTOR","KITCHEN TIPS","ANALYTICS","EXIT" };
            for (int i = 0; i < 6; i++) {
                Rectangle r = { 300, 180 + i * 70, 300, 50 };
                bool h = CheckCollisionPointRec(mouse, r);
                DrawRectangleRounded(r, 0.3f, 6, h ? hover : btn);
                DrawIcon(r.x + 25, r.y + 25, ORANGE);

                if (strcmp(labels[i], "INGREDIENT SUBSTITUTIONS") == 0) {
                    DrawText(labels[i], r.x + 60, r.y + 18, 15, textColor);
                }
                else {
                    DrawText(labels[i], r.x + 60, r.y + 15, 20, textColor);
                }

                if (h && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {

                    //  AUDIO PATCH 
                    if (sfxEnabled)
                        PlaySound(clickSound);

                    if (i == 0) StartScreenTransition(MANAGE_RECIPES);
                    else if (i == 1) StartScreenTransition(SUBSTITUTIONS);
                    else if (i == 2) StartScreenTransition(UNIT_CONVERTER);
                    else if (i == 3) StartScreenTransition(TIPS);
                    else if (i == 4) StartScreenTransition(ANALYTICS);
                    else {
                        SaveRecipes();
                        CloseWindow();
                    }
                }
            }
        }


        // ===== MANAGE RECIPES =====
        else if (currentScreen == MANAGE_RECIPES) {
            DrawRectangleRounded({ 20, 15, 260, 40 }, 0.25f, 8, Color{ 255,255,255,180 });
            DrawText("Manage Recipes", 30, 20, 30, btn);

            Rectangle addBtn = { 30,70,200,40 };
            bool hAdd = CheckCollisionPointRec(mouse, addBtn);              
            DrawRectangleRounded(addBtn, 0.3f, 6, hAdd ? hover : btn);      
            DrawText("Add Recipe", 70, 80, 20, textColor);
            if (hAdd && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlaySound(clickSound);
               
                inputMode = 1; isTyping = true; textBuffer.clear();
            }

            DrawText("Recipes", 30, 130, 22, hover);
            for (int i = 0; i < recipeCount; i++) {
                Rectangle r = { 30,170 + i * 35,200,30 };
                bool h = CheckCollisionPointRec(mouse, r);
                DrawRectangleRec(r, h ? LIGHTGRAY : WHITE);
                DrawText(recipes[i].title.c_str(), r.x + 5, r.y + 7, 18, BLACK);
                if (h && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    PlaySound(clickSound);
                selectedRecipe = i;
                analytics.recipeViews[i]++;
            }
            }

            if (selectedRecipe != -1) {
                Recipe& r = recipes[selectedRecipe];
                DrawText(r.title.c_str(), 260, 130, 26, btn);

                DrawRectangle(260, 170, 260, 260, WHITE);
                DrawText("Ingredients:", 270, 175, 20, textColor);
                for (int i = 0; i < r.ingredientCount; i++)
                    DrawText(("- " + r.ingredients[i]).c_str(), 270, 205 + i * 22, 18, BLACK);

                DrawRectangle(540, 170, 320, 260, WHITE);
                DrawText("Instructions:", 550, 175, 20, textColor);
                DrawWrappedText(r.instructions, 550, 205, 18, 300, BLACK);

                Rectangle addIng = { 260,440,200,35 };
                bool hIng = CheckCollisionPointRec(mouse, addIng);           // hover
                DrawRectangleRounded(addIng, 0.3f, 6, hIng ? hover : btn);   // hover
                DrawText("Add Ingredient", 285, 448, 18, textColor);

                Rectangle addInst = { 540,440,220,35 };
                bool hInst = CheckCollisionPointRec(mouse, addInst);         // hover
                DrawRectangleRounded(addInst, 0.3f, 6, hInst ? hover : btn); // hover
                DrawText("Add Instructions", 565, 448, 18, textColor);

                Rectangle remRec = { 260,500,200,35 };
                bool hRem = CheckCollisionPointRec(mouse, remRec);           // hover
                DrawRectangleRounded(remRec, 0.3f, 6, hRem ? hover : btn);   // hover
                DrawText("Remove Recipe", 285, 508, 18, textColor);

                // Clicks
                if (hIng && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    PlaySound(clickSound); inputMode = 2; isTyping = true; textBuffer.clear(); }
                if (hInst && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    PlaySound(clickSound); inputMode = 3; isTyping = true; textBuffer.clear(); }
                if (hRem && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    PlaySound(clickSound);
                    for (int j = selectedRecipe; j < recipeCount - 1; j++) recipes[j] = recipes[j + 1];
                    recipeCount--; selectedRecipe = -1; SaveRecipes();
                }
            }

            // Typing input
            if (isTyping) {
                DrawRectangle(260, 70, 600, 40, WHITE);
                DrawText(textBuffer.c_str(), 270, 80, 20, BLACK);
                int key = GetCharPressed();
                while (key > 0) { if (key >= 32 && key <= 125) textBuffer.push_back((char)key); key = GetCharPressed(); }
                if (IsKeyPressed(KEY_BACKSPACE) && !textBuffer.empty()) textBuffer.pop_back();
                if (IsKeyPressed(KEY_ENTER)) {
                    if (selectedRecipe != -1) {
                        Recipe& r = recipes[selectedRecipe];
                        if (inputMode == 2 && r.ingredientCount < 10) r.ingredients[r.ingredientCount++] = textBuffer;
                        else if (inputMode == 3) r.instructions = textBuffer;
                    }
                    else if (inputMode == 1 && recipeCount < 20) {
                        recipes[recipeCount].title = textBuffer;
                        recipes[recipeCount].ingredientCount = 0;
                        recipes[recipeCount].instructions = "";
                        recipeCount++;
                    }
                    textBuffer.clear(); isTyping = false; inputMode = 0; SaveRecipes();
                }
            }

            // Back button (already correct)
            Rectangle backBtn = { 50,540,120,40 };
            bool hBack = CheckCollisionPointRec(mouse, backBtn);
            DrawRectangleRounded(backBtn, 0.3f, 6, hBack ? hover : btn);
            DrawText("Back", backBtn.x + 25, backBtn.y + 10, 20, textColor);
            if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlaySound(clickSound);

                StartScreenTransition(MAIN_MENU);
                selectedRecipe = -1;
            }
        }

       // ===== SUBSTITUTIONS =====
        else if (currentScreen == SUBSTITUTIONS) {
            DrawRectangleRounded(
                { 240, 15, (float)MeasureText("Ingredient Substitutions", 32) + 20, 40 },
                0.25f, 8, Color{ 255,255,255,180 }
            );
            DrawText("Ingredient Substitutions", 250, 20, 32, btn);

            DrawRectangleRounded(
                { 225, 60, (float)MeasureText("Select an ingredient to see substitutions", 20) + 20, 32 },
                0.25f, 8, Color{ 255,255,255,180 }
            );
            DrawText("Select an ingredient to see substitutions", 230, 65, 20, textColor);
            // Two-column layout for ingredient buttons
            int colWidth = 250;
            int rowHeight = 50;
            int startX[2] = { 50, 320 }; // column positions
            int startY = 120;
            int totalRows = (subCount + 1) / 2; // total rows needed
            for (int i = 0; i < subCount; i++) {
                int col = i % 2;
                int row = i / 2;
                Rectangle r = { startX[col], startY + row * rowHeight, 220, 40 };
                bool h = CheckCollisionPointRec(mouse, r);
                DrawRectangleRounded(r, 0.3f, 6, h ? hover : btn);
                DrawText(subIngredients[i].c_str(), r.x + 10, r.y + 10, 20, textColor);
                if (h && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    analytics.subUsage[i]++;
                    selectedSub = i;
                    PlaySound(clickSound);

                }
            }

            // Substitution display box - placed below the buttons
            if (selectedSub != -1) {
                int boxY = startY + totalRows * rowHeight + 20;
                DrawRectangle(50, boxY, 600, 100, WHITE);
                DrawWrappedText("Substitutions: " + subValues[selectedSub], 60, boxY + 15, 20, 580, BLACK);
            }

            // Back button - changed color so it stands out
            Color backBtnColor = { 255, 140, 180, 255 }; // slightly different pink
            Rectangle backBtn = { 700,500,120,40 };
            bool hBack = CheckCollisionPointRec(mouse, backBtn);
            DrawRectangleRounded(backBtn, 0.3f, 6, hBack ? hover : btn);
            DrawText("Back", backBtn.x + 25, backBtn.y + 10, 20, textColor);
            if (CheckCollisionPointRec(mouse, backBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlaySound(clickSound);

                StartScreenTransition(MAIN_MENU); selectedSub = -1;
            }
            }
            
               // ===== UNIT CONVERTER =====
        else if (currentScreen == UNIT_CONVERTER) {
            // ---- TITLE (smaller upper box) ----
            const char* titleText = "Unit Converter";
            int titleFontSize = 32;
            int titleWidth = MeasureText(titleText, titleFontSize);

            // explicit top-center anchor
            int titleX = (GetScreenWidth() - titleWidth) / 2;
            int titleY = 22;

            DrawRectangleRounded(
                { (float)(titleX - 12), (float)titleY, (float)(titleWidth + 24), 42 },
                0.28f, 8, Color{ 255,255,255,170 }
            );
            DrawText(titleText, titleX, titleY + 5, titleFontSize, btn);


            // ---- SUBTITLE (separate, lower, never touching) ----
            const char* subText = "Select a conversion and enter a value";
            int subFontSize = 20;
            int subWidth = MeasureText(subText, subFontSize);

            int subX = (GetScreenWidth() - subWidth) / 2;
            int subY = titleY + 52;   // guaranteed gap

            DrawRectangleRounded(
                { (float)(subX - 14), (float)subY, (float)(subWidth + 28), 32 },
                0.28f, 8, Color{ 255,255,255,155 }
            );
            DrawText(subText, subX, subY + 7, subFontSize, textColor);

            // ---- BUTTON GRID (4 per row) ----
            int startX = 80;
            int startY = 120;
            int btnW = 180;
            int btnH = 45;
            int gapX = 20;
            int gapY = 20;

            for (int i = 0; i < UNIT_COUNT; i++) {
                int row = i / 4;
                int col = i % 4;

                Rectangle r = {
                    startX + col * (btnW + gapX),
                    startY + row * (btnH + gapY),
                    btnW,
                    btnH
                };

                bool h = CheckCollisionPointRec(mouse, r);
                DrawRectangleRounded(r, 0.3f, 6, h ? hover : btn);
                DrawText(unitNames[i], r.x + 10, r.y + 12, 16, DARKGRAY);

                if (h && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    PlaySound(clickSound);

                    selectedUnit = i;
                    analytics.unitUsage[i]++;
                    unitInput.clear();
                    typingUnitValue = true;
                }
            }

            // ---- INPUT BOX ----
            if (selectedUnit != -1) {
                DrawText("Enter value:", 80, 310, 20, textColor);
                DrawRectangle(80, 340, 300, 40, WHITE);
                DrawText(unitInput.c_str(), 90, 350, 20, BLACK);

                int key = GetCharPressed();
                while (key > 0) {
                    if ((key >= '0' && key <= '9') || key == '.') {
                        unitInput.push_back((char)key);
                    }
                    key = GetCharPressed();
                }

                if (IsKeyPressed(KEY_BACKSPACE) && !unitInput.empty()) {
                    unitInput.pop_back();
                }
            }

            // ---- CALCULATION  ----
            string resText = "";

            if (selectedUnit != -1 && !unitInput.empty() && unitInput != ".") {
                float value = stof(unitInput);
                float result = value * unitFactors[selectedUnit];
                resText = "Converted Value: " + to_string(result);
            }

            // ---- RESULT BOX ----
            DrawRectangleRounded({ 80, 420, 740, 50 }, 0.2f, 6, WHITE);
            DrawText("Result:", 100, 430, 22, btn);

            if (!resText.empty()) {
                DrawText(resText.c_str(), 100, 445, 22, DARKGRAY);
            }

            // ---- BACK BUTTON ----
            Rectangle backBtn = { 50, 500, 120, 40 };
            bool hBack = CheckCollisionPointRec(mouse, backBtn);
            DrawRectangleRounded(backBtn, 0.3f, 6, hBack ? hover : btn);
            DrawText("Back", backBtn.x + 25, backBtn.y + 10, 20, textColor);

            if (CheckCollisionPointRec(mouse, backBtn) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                StartScreenTransition(MAIN_MENU);
                selectedUnit = -1;
                unitInput.clear();
                PlaySound(clickSound);

            }
            }


            // ===== KITCHEN TIPS =====
        else if (currentScreen == TIPS) {

            // ---- TITLE (smaller upper box) ----
            const char* titleText = "Kitchen Tips";
            int titleFontSize = 32;
            int titleWidth = MeasureText(titleText, titleFontSize);

            // explicit top-center anchor
            int titleX = (GetScreenWidth() - titleWidth) / 2;
            int titleY = 22;

            DrawRectangleRounded(
                { (float)(titleX - 12), (float)titleY, (float)(titleWidth + 24), 42 },
                0.28f, 8, Color{ 255,255,255,170 }
            );
            DrawText(titleText, titleX, titleY + 5, titleFontSize, btn);


            // ---- SUBTITLE (separate, lower, never touching) ----
            const char* subText = "Tip of the Day";
            int subFontSize = 20;
            int subWidth = MeasureText(subText, subFontSize);

            int subX = (GetScreenWidth() - subWidth) / 2;
            int subY = titleY + 52;   // guaranteed gap

            DrawRectangleRounded(
                { (float)(subX - 14), (float)subY, (float)(subWidth + 28), 32 },
                0.28f, 8, Color{ 255,255,255,155 }
            );
            DrawText(subText, subX, subY + 7, subFontSize, textColor);
            // Tip card
            Rectangle tipBox = { 100, 130, 700, 160 };
            DrawRectangleRounded(tipBox, 0.25f, 8, WHITE);

            // ---- CENTER WRAPPED TEXT INSIDE CARD ----
            int fontSize = 22;
            int maxWidth = 660;

            // Estimate wrapped text height
            int lineHeight = fontSize + 4;
            int textWidth = MeasureText(kitchenTips[tipOfTheDay], fontSize);
            int lines = (textWidth / maxWidth) + 1;
            int textHeight = lines * lineHeight;

            // Center position
            int textX = tipBox.x + (tipBox.width - maxWidth) / 2;
            int textY = tipBox.y + (tipBox.height - textHeight) / 2;

            DrawWrappedText(
                kitchenTips[tipOfTheDay],
                textX,
                textY,
                fontSize,
                maxWidth,
                DARKGRAY
            );

            // Get New Tip button
            Rectangle newTipBtn = { 350, 330, 200, 45 };
            bool hNewTip = CheckCollisionPointRec(mouse, newTipBtn);
            DrawRectangleRounded(newTipBtn, 0.3f, 6, hNewTip ? hover : btn);
            DrawText("Get New Tip", newTipBtn.x + 35, newTipBtn.y + 12, 20, textColor);

            if (hNewTip && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                analytics.tipsViewed++;
                PlaySound(clickSound);
                tipOfTheDay = rand() % TIP_COUNT;
            }
            // Back button
            Rectangle backBtn = { 50, 500, 120, 40 };
            bool hBack = CheckCollisionPointRec(mouse, backBtn);
            DrawRectangleRounded(backBtn, 0.3f, 6, hBack ? hover : btn);
            DrawText("Back", backBtn.x + 25, backBtn.y + 10, 20, textColor);

            if (CheckCollisionPointRec(mouse, backBtn) &&
                IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlaySound(clickSound);
                StartScreenTransition(MAIN_MENU);
            }
            }

			// ===== ANALYTICS =====
        else if (currentScreen == ANALYTICS)
        {
            // ================= TITLE =================
            const char* titleText = "User Analytics";
            int titleFontSize = 34;
            int titleWidth = MeasureText(titleText, titleFontSize);
            int titleX = (GetScreenWidth() - titleWidth) / 2;
            int titleY = 22;

            DrawRectangleRounded(
                { (float)(titleX - 14), (float)titleY,
                  (float)(titleWidth + 28), 44 },
                0.28f, 8, Color{ 255,255,255,170 }
            );
            DrawText(titleText, titleX, titleY + 6, titleFontSize, btn);

            // ================= CARD BACKGROUND =================
            Rectangle card = { 80, 90, 740, 360 };
            DrawRectangleRounded(card, 0.25f, 10, WHITE);

            int leftX = 120;
            int rightX = 420;
            int startY = 130;
            int gap = 42;

            // ================= MOST VISITED FEATURE =================
            const char* featureNames[4] = {
                "Manage Recipes",
                "Ingredient Substitutions",
                "Unit Converter",
                "Kitchen Tips"
            };

            int maxFeature = -1;
            int maxFeatureCount = 0;
            for (int i = 0; i < 4; i++)
            {
                if (analytics.screenVisits[i] > maxFeatureCount)
                {
                    maxFeatureCount = analytics.screenVisits[i];
                    maxFeature = i;
                }
            }

            DrawText("Most Visited Feature:", leftX, startY, 22, textColor);
            DrawText(
                (maxFeature != -1) ? featureNames[maxFeature] : "No data yet",
                rightX, startY, 22, DARKGRAY
            );

            // ================= MOST USED SUBSTITUTION =================
            int maxSub = -1;
            int maxSubCount = 0;
            for (int i = 0; i < subCount; i++)
            {
                if (analytics.subUsage[i] > maxSubCount)
                {
                    maxSubCount = analytics.subUsage[i];
                    maxSub = i;
                }
            }

            DrawText("Most Used Substitution:", leftX, startY + gap, 22, textColor);
            DrawText(
                (maxSub != -1) ? subIngredients[maxSub].c_str() : "No data yet",
                rightX, startY + gap, 22, DARKGRAY
            );

            // ================= MOST VIEWED RECIPE =================
            int maxRecipe = -1;
            int maxViews = 0;
            for (int i = 0; i < recipeCount; i++)
            {
                if (analytics.recipeViews[i] > maxViews)
                {
                    maxViews = analytics.recipeViews[i];
                    maxRecipe = i;
                }
            }

            DrawText("Most Viewed Recipe:", leftX, startY + gap * 2, 22, textColor);
            DrawText(
                (maxRecipe != -1) ? recipes[maxRecipe].title.c_str() : "No data yet",
                rightX, startY + gap * 2, 22, DARKGRAY
            );

            // ================= TIPS VIEWED =================
            DrawText("Total Tips Viewed:", leftX, startY + gap * 3, 22, textColor);
            DrawText(
                TextFormat("%d", analytics.tipsViewed),
                rightX, startY + gap * 3, 22, DARKGRAY
            );



            // ================= BACK BUTTON =================
            Rectangle backBtn = { 50, 500, 120, 40 };
            bool hBack = CheckCollisionPointRec(mouse, backBtn);
            DrawRectangleRounded(backBtn, 0.3f, 6, hBack ? hover : btn);
            DrawText("Back", backBtn.x + 25, backBtn.y + 10, 20, textColor);

            if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                PlaySound(clickSound);
                StartScreenTransition(MAIN_MENU);
            }
            }


			// ---- FADE OVERLAY ----

            if (isTransitioning)
            {
                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                    Fade(BLACK, fadeAlpha / 255.0f));
            }

        EndDrawing();
    }

    UnloadTexture(background);
    UnloadMusicStream(bgMusic);
    UnloadSound(clickSound);
   

    CloseAudioDevice();
    SaveAnalytics();
    CloseWindow();
    return 0;
}

// -------------------- HELPER FUNCTIONS --------------------
void DrawIcon(int x, int y, Color c) {
    DrawCircle(x, y, 12, c);
    DrawCircleLines(x, y, 12, DARKGRAY);
}

// -------------------- FILE HANDLING --------------------
void SaveRecipes() {
    ofstream file("recipes.txt");
    for (int i = 0; i < recipeCount; i++) {
        file << "RECIPE\n";
        file << "Title:" << recipes[i].title << "\n";
        file << "Ingredients:\n";
        for (int j = 0; j < recipes[i].ingredientCount; j++)
            file << recipes[i].ingredients[j] << "\n";
        file << "END_INGREDIENTS\n";
        file << "Instructions:\n";
        file << recipes[i].instructions << "\n";
        file << "END_RECIPE\n";
    }
    file.close();
}

void LoadDefaultRecipes() {
    recipeCount = 0;
    // Pancakes
    recipes[recipeCount].title = "Pancakes";
    recipes[recipeCount].ingredientCount = 3;
    recipes[recipeCount].ingredients[0] = "Flour";
    recipes[recipeCount].ingredients[1] = "Milk";
    recipes[recipeCount].ingredients[2] = "Eggs";
    recipes[recipeCount].instructions = "Mix ingredients and cook on a pan.";
    recipeCount++;
    // Scrambled Eggs
    recipes[recipeCount].title = "Scrambled Eggs";
    recipes[recipeCount].ingredientCount = 2;
    recipes[recipeCount].ingredients[0] = "Eggs";
    recipes[recipeCount].ingredients[1] = "Butter";
    recipes[recipeCount].instructions = "Beat eggs and cook with butter on low heat.";
    recipeCount++;
    // Fruit Salad
    recipes[recipeCount].title = "Fruit Salad";
    recipes[recipeCount].ingredientCount = 3;
    recipes[recipeCount].ingredients[0] = "Apple";
    recipes[recipeCount].ingredients[1] = "Banana";
    recipes[recipeCount].ingredients[2] = "Orange";
    recipes[recipeCount].instructions = "Chop all fruits and mix in a bowl.";
    recipeCount++;
}

void LoadRecipes() {
    ifstream check("recipes.txt");
    if (!check.is_open()) {
        LoadDefaultRecipes();
        SaveRecipes(); 
        return;
    }
    check.close();

    recipeCount = 0;
    ifstream file("recipes.txt");
    if (!file.is_open()) return;

    string line;
    Recipe temp;
    while (getline(file, line)) {
        if (line == "RECIPE") {
            temp.ingredientCount = 0;
            temp.instructions = "";
        }
        else if (line.rfind("Title:", 0) == 0) {
            temp.title = line.substr(6);
        }
        else if (line == "Ingredients:") {
            while (getline(file, line) && line != "END_INGREDIENTS")
                temp.ingredients[temp.ingredientCount++] = line;
        }
        else if (line == "Instructions:") {
            getline(file, temp.instructions);
        }
        else if (line == "END_RECIPE") {
            if (recipeCount < 20) recipes[recipeCount++] = temp;
        }
    }
    file.close();

    // If file is empty, load defaults
    if (recipeCount == 0) {
        LoadDefaultRecipes();
        SaveRecipes();
    }
}

// Load substitutions
void LoadSubstitutions() {
    subCount = 0;
    ifstream file("substitutions.txt");
    if (!file.is_open()) return;

    string line;
    while (getline(file, line) && subCount < MAX_SUBS) {
        int pos = line.find(':');
        if (pos != string::npos) {
            subIngredients[subCount] = line.substr(0, pos);
            subValues[subCount] = line.substr(pos + 1);
            subCount++;
        }
    }
    file.close();
}

// -------------------- TEXT WRAPPING --------------------
void DrawWrappedText(const string& text, int x, int y, int fontSize, int boxWidth, Color color) {
    string word = "";
    int curX = x;
    int curY = y;
    for (char c : text) {
        if (c == ' ' || c == '\n') {
            string toDraw = word + " ";
            if (MeasureText(toDraw.c_str(), fontSize) + curX - x > boxWidth) {
                curY += fontSize + 4;
                curX = x;
            }
            DrawText(toDraw.c_str(), curX, curY, fontSize, color);
            curX += MeasureText(toDraw.c_str(), fontSize);
            word.clear();
        }
        else {
            word += c;
        }
    }
    if (!word.empty()) {
        if (MeasureText(word.c_str(), fontSize) + curX - x > boxWidth) {
            curY += fontSize + 4;
            curX = x;
        }
        DrawText((word + " ").c_str(), curX, curY, fontSize, color);
    }
}
// -------------------- SCREEN TRANSITION --------------------
void StartScreenTransition(Screen targetScreen)
{
    if (!isTransitioning)
    {
        isTransitioning = true;
        fadeOut = true;
        fadeAlpha = 0.0f;
        nextScreen = targetScreen;
    }
}

void UpdateFade(float deltaTime)
{
    if (!isTransitioning) return;

    if (fadeOut)
    {
        fadeAlpha += fadeSpeed * deltaTime;
        if (fadeAlpha >= 255.0f)
        {
            fadeAlpha = 255.0f;
            currentScreen = nextScreen;

            if (currentScreen >= 0 && currentScreen < 4)
            {
                analytics.screenVisits[currentScreen]++;
            }
            fadeOut = false;
        }
    }
    else
    {
        fadeAlpha -= fadeSpeed * deltaTime;
        if (fadeAlpha <= 0.0f)
        {
            fadeAlpha = 0.0f;
            isTransitioning = false;
        }
    }
}
// -------------------- SAVE ANALYTICS --------------------
void SaveAnalytics()
{
    ofstream file("analytics.txt");
    if (!file.is_open()) return;

    for (int i = 0; i < 4; i++) file << analytics.screenVisits[i] << " ";
    file << "\n";

    for (int i = 0; i < UNIT_COUNT; i++) file << analytics.unitUsage[i] << " ";
    file << "\n";

    for (int i = 0; i < subCount; i++) file << analytics.subUsage[i] << " ";
    file << "\n";

    file << analytics.tipsViewed << "\n";
    file.close();
}
// -------------------- LOAD ANALYTICS --------------------
void LoadAnalytics()
{
    ifstream file("analytics.txt");
    if (!file.is_open()) return;

    for (int i = 0; i < 4; i++) file >> analytics.screenVisits[i];
    for (int i = 0; i < UNIT_COUNT; i++) file >> analytics.unitUsage[i];
    for (int i = 0; i < subCount; i++) file >> analytics.subUsage[i];
    file >> analytics.tipsViewed;

    file.close();
}