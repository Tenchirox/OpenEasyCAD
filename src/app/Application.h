#ifndef APPLICATION_H
#define APPLICATION_H

#include <QApplication>

class Application : public QApplication {
    Q_OBJECT

public:
    Application(int& argc, char** argv);
    ~Application() override = default;

    static Application* instance();
    
    void initialize();

private:
    void setupStyleSheet();
};

#endif // APPLICATION_H
