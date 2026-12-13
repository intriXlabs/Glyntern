#include <iostream>
#include <vector>
#include <string>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>

#elif defined(__linux__) || defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#include <sys/ioctl.h>

#else
#error "Unsupported platform"
#endif

class Glyntern {
private:
    bool init = false;

    struct rgb {
        int r, g, b;
    };

private:
    int startRow=0, startCol=0;
    int endRow=0, endCol=0;

    int height=4, width=3;

    // each line is pre made to keep it simple and easy to render - also another reason
    // take out any model from IDEA.md and pase it carefully here
    std::string line[4]={
        "▂▂▂",
        "██▒",
        "█▒▒",
        "╰▬╯"
    };

    // few basic colors
    rgb ballonColor = {0, 255, 204};
    std::string ballonColorString = "\033[38;2;0;255;204m"; // cyan color for the lantern
    rgb ballonIllumationColor = {255, 255, 255}; // white color for the illumation effect

    // element color which is burning inside the lantern
    rgb elementColor = {255, 162, 0}; // orange color for fire
    // dev notes - this is not needed because illumation itself is a fg color so it is not needed to be converted into string
    //std::string elementColorString = "\033[38;2;255;162;0m"; // orange color for fire
    rgb elementIllumationColor = {255, 0, 0}; // red color for fire

    // wire color
    rgb wireColor = {255, 255, 255}; // white color for wire - terminal color contrastyy
    std::string wireColorString = "\033[38;2;255;255;255m"; // white color for wire

    // gradient array - it gonna be used to give a gradient effect on the lantern and the element inside it
    // get made during construction of the object
    std::vector<rgb> ballonIllumationGradient, elementIllumationGradient;

private:
    // floats for every dimension of lantern - needed
    float currentRowFloat = 0.0f, currentColFloat = 0.0f; // current position of the lantern
    float endRowFloat = 0.0f, endColFloat = 0.0f; // end position of the lantern

    // physics simulation here
    int iterationCount = 0; // to keep track of the current iteration count

    float howMuchToMoveTopPerIteration = 0.5f; // how much to move the lantern up per iteration
    // wind simulation - it is gonna be used to move the lantern left and right
    float howMuchToMoveLeftPerIteration = 0.2f; // how much to move the lantern left per iteration
    // right one - btw yeah winds can crash eachother too means left and right winds can cancel eachother out and it is gonna be used to move the lantern left and right
    float howMuchToMoveRightPerIteration = 0.5f; // how much to move the lantern right per iteration
    // gravity - how much lantern try cancel top lift, 2 coz it is gonna be used to simulate bit of weight
    float howMuchToMoveDownPerIteration = 0.2f; // how much to move the lantern down per iteration

private:
    // these are varibale to keep track of the current illumination index for the lantern and the element inside it
    int ballonIllumationIndex = 0;
    int elementIllumationIndex = 0;

    // not needed btw - it is to not making it complicate for simeone wworking on code
    std::string ballonIllumationColorString, elementIllumationColorString;

private:
    // this section is for terminal support - to ensure it atleast runs on your linux or windows terminal
    
    int terminalRows = 0;
    int terminalCols = 0;

    bool fetchTerminalDimensions() {
        int tempRows = 0;
        int tempCols = 0;

        #if defined(__linux__) || defined(__APPLE__)
        try {
            struct winsize ws {};

            if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1)
                throw std::runtime_error("Terminal dimension extraction failed.");

            if (ws.ws_row == 0 || ws.ws_col == 0)
                throw std::runtime_error("Invalid terminal dimensions.");

            tempRows = ws.ws_row;
            tempCols = ws.ws_col;
        }
        catch (const std::exception& e) {
            std::cerr << "[Treyonic] " << e.what() << "\n";
            return false;
        }

        #elif defined(_WIN32)
        try {
            HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);

            CONSOLE_SCREEN_BUFFER_INFO ws{};

            if (console == INVALID_HANDLE_VALUE ||
                console == nullptr ||
                !GetConsoleScreenBufferInfo(console, &ws)) {
                throw std::runtime_error("Terminal dimension extraction failed.");
            }

            tempRows = ws.srWindow.Bottom - ws.srWindow.Top + 1;
            tempCols = ws.srWindow.Right - ws.srWindow.Left + 1;

            if (tempRows == 0 || tempCols == 0)
                throw std::runtime_error("Invalid terminal dimensions.");
        }
        catch (const std::exception& e) {
            std::cerr << "[Treyonic] " << e.what() << "\n";
            return false;
        }

        #else
            std::cerr << "[Treyonic] Warning: Terminal dimension extraction not supported on this platform.\n";
            return false;
        #endif

        terminalRows = tempRows;
        terminalCols = tempCols;
        return true;
    }


private:
    // Build a 16-slot closed-loop gradient between two colors placed at two
    // diametrically opposite indices (must satisfy (b - a + 16) % 16 == 8).
    // Interpolates along the shorter arc on each side so the loop seam is smooth.
    std::vector<rgb> makeIlluminationGradient(rgb colorA, rgb colorB, int indexA, int indexB) {
        const int N = 16;

        // enforce the "same distance both sides" precondition (no assert needed)
        if (((indexB - indexA + N) % N) != N / 2) {
            return std::vector<rgb>(); // invalid anchors → empty, caller can check
        }

        std::vector<rgb> grad(N);

        for (int i = 0; i < N; i++) {
            int d    = (i - indexA + N) % N;          // forward distance from A
            int step = (d <= N / 2) ? d : N - d;      // 0,1,..,8,..,1 ping-pong
            float t  = step / float(N / 2);           // 0.0 at A, 1.0 at B

            // manual round-half-away-from-zero (matches std::lround, no <cmath>)
            grad[i].r = colorA.r + int((colorB.r - colorA.r) * t + (colorB.r >= colorA.r ? 0.5f : -0.5f));
            grad[i].g = colorA.g + int((colorB.g - colorA.g) * t + (colorB.g >= colorA.g ? 0.5f : -0.5f));
            grad[i].b = colorA.b + int((colorB.b - colorA.b) * t + (colorB.b >= colorA.b ? 0.5f : -0.5f));
        }
        return grad;
    }

    std::string convertColorToFgString(rgb color) {
        std::string colorString = "\033[38;2;" + std::to_string(color.r) + ";" + std::to_string(color.g) + ";" + std::to_string(color.b) + "m";
        return colorString;
    }

    std::string positionHelper(int row, int col) {
        return "\033[" + std::to_string(row+1) + ";" + std::to_string(col+1) + "H";
    }

    std::string convertColorToBgString(rgb color) {
        std::string colorString = "\033[48;2;" + std::to_string(color.r) + ";" + std::to_string(color.g) + ";" + std::to_string(color.b) + "m";
        return colorString;
    }

private:
    // this is very important part - it decides howw the lantern going to render and handeling color and all, just go step wise
    std::string masterString="";

    // draw the lantern
    void draw() {

        masterString.clear();

        // Entire rectangle must be inside terminal boundaries.
        if (startRow < 0 || startCol < 0 ||
            startRow + 4 > terminalRows ||
            startCol + 3 > terminalCols)
            return;

        // Line 0: top rim
        masterString += positionHelper(startRow, startCol)
                    + convertColorToFgString(ballonColor)
                    + line[0] + "\033[0m";

        // Lines 1 and 2: balloon illumination
        for (int rowOff = 1; rowOff <= 2; ++rowOff) {

            masterString += positionHelper(startRow + rowOff, startCol);

            const std::string& src = line[rowOff];
            int glyphIdx = 0;

            for (size_t i = 0; i < src.size();) {

                size_t len = (unsigned char)src[i] < 0x80 ? 1
                        : ((unsigned char)src[i] >> 5) == 0x6 ? 2
                        : ((unsigned char)src[i] >> 4) == 0xE ? 3
                        : 4;

                rgb bg = ballonIllumationGradient[
                    (ballonIllumationIndex + glyphIdx) %
                    ballonIllumationGradient.size()
                ];

                masterString += convertColorToFgString(ballonColor)
                            + convertColorToBgString(bg)
                            + src.substr(i, len);

                i += len;
                ++glyphIdx;
            }

            masterString += "\033[0m";
        }

        // Line 3: wire / element / wire
        masterString += positionHelper(startRow + 3, startCol);

        const std::string& src = line[3];

        masterString += wireColorString + src.substr(0, 3);

        masterString += convertColorToFgString(
            elementIllumationGradient[
                elementIllumationIndex % elementIllumationGradient.size()
            ]
        ) + src.substr(3, 3);

        masterString += wireColorString + src.substr(6, 3);

        masterString += "\033[0m";
    }

    void drawCleanSpace() {
        // drawing a empty space to clean the previous lantern position
        std::cout << "\033[0m"; // Reset terminal colors to default
        for (int row = startRow; row < endRow; ++row) {
            std::cout << positionHelper(row, startCol);
            for (int col = startCol; col < endCol; ++col) {
                std::cout << " "; // print a space to clear the previous lantern position
            }
        }
    }

public:
    Glyntern(int startRow, int startCol){

        if(!fetchTerminalDimensions()) {
            std::cerr << "Error: Unable to fetch terminal dimensions." << std::endl;
            return;
        }

        // bit of safety
        if ((startRow < 0 || startCol < 0) || (height <= 0 || width <= 0)) {
            std::cerr << "Error: startRow and startCol must be non-negative." << std::endl;
            return;
        }

        // terminal check
        if (startRow + height > terminalRows || startCol + width > terminalCols) {
            std::cerr << "Error: Lantern dimensions exceed terminal size." << std::endl;
            return;
        }
            
        this->startRow = startRow;
        this->startCol = startCol;

        currentRowFloat = static_cast<float>(startRow);
        currentColFloat = static_cast<float>(startCol);

        // yeah just this but know to change height width if you change the model in line[] array
        endRow = startRow + height;
        endCol = startCol + width;

        // for the gradient for the ballon and the element inside it
        // i know 0 and 8 are the diametrically opposite indices for the gradient array of size 16
        ballonIllumationGradient = makeIlluminationGradient(ballonColor, ballonIllumationColor, 0, 8);
        // 3 and 11 becayse synced color looks shit honestly - so i just changed it to 3 and 11 and it looks good | astehtic only
        elementIllumationGradient = makeIlluminationGradient(elementColor, elementIllumationColor, 3, 11);

        // chosing which color and then converting it into the string and saving it
        // dev notes - this will change in future rapidaly to produce colors both
        // bg becauuse it is gonna be used for the illumation effect of the lantern's low shade side which needs bg to operate
        ballonIllumationColorString = convertColorToBgString(ballonIllumationGradient[ballonIllumationIndex]);
        // fg because element is small and fg is needed
        elementIllumationColorString = convertColorToFgString(elementIllumationGradient[elementIllumationIndex]);

        draw(); // draw the lantern and save it in masterString

        std::cout << masterString; // print the master string to the terminal, no write needed and i know i can but std::cout is enough for our case, you can use 
        // but it is linyux specific and i want to keep it simple and easy to usable for windows and linux both, so i am using std::cout only

        init = true; // set the init flag to true after successful initialization
    }

    // destructor to reset terminal colors when the object is destroyed
    ~Glyntern() {
        std::cout << "\033[0m"; // Reset terminal colors to default
    }
    
    int nextFrame() {

        if(init == false) {
            std::cerr << "Error: Glyntern object not initialized properly." << std::endl;
            return -1; // Error code for uninitialized object
        }

        // preparing clean space for the next frame
        drawCleanSpace();

        // --- 1. apply the four direction values directly ---
        float deltaRow = (float)howMuchToMoveDownPerIteration
                    - (float)howMuchToMoveTopPerIteration;   // down positive, up negative
        float deltaCol = (float)howMuchToMoveRightPerIteration
                    - (float)howMuchToMoveLeftPerIteration;  // right positive, left negative

        currentRowFloat += deltaRow;
        currentColFloat += deltaCol;

        // --- 2. "totally disappeared" check on the INTEGER rect draw() uses ---
        int drawRow = (int)(currentRowFloat + 0.5f);
        int drawCol = (int)(currentColFloat + 0.5f);

        int rectTop    = drawRow;
        int rectBottom = drawRow + height - 1;
        int rectLeft   = drawCol;
        int rectRight  = drawCol + width  - 1;

        bool fullyAbove = (rectBottom < 0);
        bool fullyBelow = (rectTop >= terminalRows);
        bool fullyLeft  = (rectRight < 0);
        bool fullyRight = (rectLeft >= terminalCols);

        if (fullyAbove || fullyBelow || fullyLeft || fullyRight) {
            return -2;
        }

        // --- 3. commit rounded position for draw() ---
        startRow = drawRow;
        startCol = drawCol;
        endRow   = startRow + height;
        endCol   = startCol + width;

        // --- 4. advance illumination ---
        ballonIllumationIndex  = (ballonIllumationIndex + 1) % 16;
        int flick = (iterationCount * 7 + 3) % 4;
        elementIllumationIndex = (elementIllumationIndex + 1 + flick) % 16;

        // --- 5. render ---
        draw();
        std::cout << masterString << std::flush;

        ++iterationCount;
        return 0;
    }
private:
    rgb convertHexToRGB(std::string hexCode) {
        if(hexCode.length() != 7 || hexCode[0] != '#') {
            std::cerr << "Error: Invalid hex code format. Expected format: #RRGGBB" << std::endl;
            return {0, 0, 0}; // Return black as a default color
        }
        rgb color;
        color.r = std::stoi(hexCode.substr(1, 2), nullptr, 16);
        color.g = std::stoi(hexCode.substr(3, 2), nullptr, 16);
        color.b = std::stoi(hexCode.substr(5, 2), nullptr, 16);
        return color;
    }

public:
// helper methods - to change things at runtime - like wind and gravity and all
    int setWind(float left, float right) {
        howMuchToMoveLeftPerIteration = left;
        howMuchToMoveRightPerIteration = right;
        return 0;
    }

    int setGravity(float down) {
        howMuchToMoveDownPerIteration = down;
        return 0;
    }

    int setLift(float up) {
        howMuchToMoveTopPerIteration = up;
        return 0;
    }

    int setBallonIlluminationGradient(std::string colorA, std::string colorB) {
        ballonIllumationGradient = makeIlluminationGradient(convertHexToRGB(colorA), convertHexToRGB(colorB), 0,8);
        return 0;
    }

    int setElementIlluminationGradient(std::string colorA, std::string colorB) {
        elementIllumationGradient = makeIlluminationGradient(convertHexToRGB(colorA), convertHexToRGB(colorB), 3,11);
        return 0;
    }

    int setBallonColor(std::string hexCode) {
        ballonColor = convertHexToRGB(hexCode);
        return 0;
    }

    int setElementColor(std::string hexCode) {
        elementColor = convertHexToRGB(hexCode);
        return 0;
    }
};