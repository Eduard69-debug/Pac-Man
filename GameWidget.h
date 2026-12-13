#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QKeyEvent>
#include <vector>
#include <string>
#include "Entity.h"
#include "Collectible.h"

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(QWidget* parent = nullptr);
    ~GameWidget() override;

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void gameLoop();
    void restartGame();
    void togglePause();

private:
    void initLevel();
    void resetPositions();
    void checkCollisions();
    void updateHud();
    void endGame(const QString& message);

    QGraphicsView* m_view = nullptr;
    QGraphicsScene* m_scene = nullptr;
    QTimer* m_timer = nullptr;
    QLabel* m_scoreLabel = nullptr;
    QLabel* m_livesLabel = nullptr;
    QPushButton* m_pauseBtn = nullptr;
    QPushButton* m_restartBtn = nullptr;

    Player* m_player = nullptr;
    std::vector<Enemy*> m_enemies;
    std::vector<Collectible*> m_collectibles;

    int m_score = 0;
    int m_lives = Config::STARTING_LIVES;
    int m_startDelayMs = Config::START_DELAY_MS;
    bool m_isPaused = false;
    bool m_isGameOver = false;
    std::vector<std::string> m_map;
};

#endif // GAMEWIDGET_H
