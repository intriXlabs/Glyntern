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
        return "\033[" + std::to_string(row) + ";" + std::to_string(col) + "H";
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

        // line 0: top rim, no illumination
        masterString += positionHelper(startRow, startCol)
                    + convertColorToFgString(ballonColor)
                    + line[0] + "\033[0m";

        // lines 1 & 2: per-glyph illumination from the gradient
        for (int rowOff = 1; rowOff <= 2; ++rowOff) {
            masterString += positionHelper(startRow + rowOff, startCol);
            const std::string& src = line[rowOff];
            int glyphIdx = 0;
            for (size_t i = 0; i < src.size(); ) {
                // walk one UTF-8 codepoint (all your glyphs are 3-byte)
                size_t len = (unsigned char)src[i] < 0x80 ? 1
                        : ((unsigned char)src[i] >> 5) == 0x6 ? 2
                        : ((unsigned char)src[i] >> 4) == 0xE ? 3
                        : 4;

                rgb bg = ballonIllumationGradient[
                    (ballonIllumationIndex + glyphIdx) % ballonIllumationGradient.size()];

                masterString += convertColorToFgString(ballonColor)
                            + convertColorToBgString(bg)
                            + src.substr(i, len);

                i += len;
                ++glyphIdx;
            }
            masterString += "\033[0m";
        }

        // line 3: wire / element / wire — split by UTF-8 codepoint, not byte
        masterString += positionHelper(startRow + 3, startCol);
        {
            const std::string& src = line[3];
            // glyph 0: wire
            masterString += wireColorString + src.substr(0, 3);
            // glyph 1: element (fg illumination)
            masterString += convertColorToFgString(
                elementIllumationGradient[elementIllumationIndex % elementIllumationGradient.size()]
            ) + src.substr(3, 3);
            // glyph 2: wire
            masterString += wireColorString + src.substr(6, 3);
        }
        masterString += "\033[0m";
    }

public:
    Glyntern(int startRow, int startCol){

        // bit of safety
        if (startRow < 0 || startCol < 0) {
            std::cerr << "Error: startRow and startCol must be non-negative." << std::endl;
            return;
        }
            
        this->startRow = startRow;
        this->startCol = startCol;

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

        // terminal dimension fetch
        if (!fetchTerminalDimensions()) {
            std::cerr << "Error: Unable to fetch terminal dimensions." << std::endl;
            return;
        }

        draw(); // draw the lantern and save it in masterString

        std::cout << masterString; // print the master string to the terminal, no write needed and i know i can but std::cout is enough for our case, you can use 
        // but it is linyux specific and i want to keep it simple and easy to usable for windows and linux both, so i am using std::cout only

    }

    // destructor to reset terminal colors when the object is destroyed
    ~Glyntern() {
        std::cout << "\033[0m"; // Reset terminal colors to default
    }

    int nextFrame() {
    }


};

int main() {
    Glyntern lantern(5, 10); // Create a Glyntern object at row 5, column 10
    return 0;
}