#include "../Glyntern.cpp"

int main(){
    Glyntern lantern(10, 10);
    lantern.setLift(0.0f);
    lantern.setGravity(0.0f);
    lantern.setWind(0.0f, 0.0f);

    while (true) {
        int result = lantern.nextFrame();

        if (result == -2) {
            std::cout << "\033[0m"; // Reset terminal colors to default
            std::cout << "\033[?25h"; // Show cursor
            break;
        }

        usleep(40000); // Sleep for 40 milliseconds
    }
}