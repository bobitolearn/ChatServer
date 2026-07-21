#include "app.h"
#include <iostream>

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::cerr << "Usage: ./ChatClientNew <ip> <port>" << std::endl;
        return -1;
    }

    App app;
    if (!app.Connect(argv[1], static_cast<uint16_t>(atoi(argv[2]))))
        return -1;

    app.Run();
    return 0;
}