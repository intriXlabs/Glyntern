#include "../Glyntern.cpp"


int main() {

    unsigned int seed = 123456789;

    auto randomValue = [&]() {
        seed = seed * 1103515245u + 12345u;
        return (seed >> 16) & 0x7FFFu;
    };

    auto randomFloat = [&]() {
        return randomValue() / 32768.0f;
    };

    auto randomHex = [&]() {
        const char* digits = "0123456789ABCDEF";
        std::string color = "#";

        for (int i = 0; i < 6; ++i)
            color += digits[randomValue() % 16];

        return color;
    };

    Glyntern* lanterns[20];
    bool alive[20] = {};

    std::cout << "\033[2J\033[H\033[?25l";

    for (int i = 0; i < 20; ++i) {

        lanterns[i] = new Glyntern(50, i * 10);

        float lift = randomFloat();

        lanterns[i]->setLift(lift);
        lanterns[i]->setGravity(lift * randomFloat());

        lanterns[i]->setWind(randomFloat(), randomFloat());

        std::string balloonA = randomHex();
        std::string balloonB = randomHex();

        lanterns[i]->setBallonColor(balloonA);
        lanterns[i]->setBallonIlluminationGradient(balloonA, balloonB);

        std::string elementA = randomHex();
        std::string elementB = randomHex();

        lanterns[i]->setElementColor(elementA);
        lanterns[i]->setElementIlluminationGradient(elementA, elementB);

        alive[i] = true;
    }

    bool active = true;

    while (active) {

        active = false;

        for (int i = 0; i < 20; ++i) {

            if (!alive[i])
                continue;

            active = true;

            if (lanterns[i]->nextFrame() == -2)
                alive[i] = false;
        }

        usleep(40000);
    }

    for (int i = 0; i < 20; ++i)
        delete lanterns[i];

    std::cout << "\033[0m\033[?25h" << std::flush;

    return 0;
}