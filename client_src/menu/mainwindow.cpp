#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <iostream>

MainWindow::MainWindow(Queue<ServerMessage>& resp, Queue<ClientMessage>& comm, QWidget* parent) : QMainWindow(parent), responses(resp),
 commands(comm), ui(new Ui::MainWindow), timer(new QTimer(this))
{
    ui->setupUi(this);
    
    ui->stackedWidget->setCurrentIndex(NAME);
    ui->titleLabel->setPixmap(QPixmap("client_src/data/menu/upscaledMainTitle.png"));
    set_mainwindow_connections();
    set_character_connections();
    audio_master.play_music();
}

void MainWindow::set_mainwindow_connections() {
    connect(timer, &QTimer::timeout,
            this, &MainWindow::timer_create_response);

    connect(ui->backButton1, &QPushButton::clicked,
            this, &MainWindow::backButton_clicked);

    connect(ui->backButton2, &QPushButton::clicked,
            this, &MainWindow::backButton_clicked);

    connect(ui->backButton3, &QPushButton::clicked,
            this, &MainWindow::backButton_clicked);
}

void MainWindow::set_character_connections(){
    connect(ui->bodyLeft, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_body);
    connect(ui->bodyLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->bodyRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_body);
    connect(ui->bodyRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);

    connect(ui->hairLeft,  &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_hair);
    connect(ui->hairLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->hairRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_hair);
    connect(ui->hairRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);

    connect(ui->shirtLeft,  &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_shirt);
    connect(ui->shirtLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->shirtRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_shirt);
    connect(ui->shirtRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);

    connect(ui->pantsLeft,  &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_pants);
    connect(ui->pantsLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->pantsRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_pants);
    connect(ui->pantsRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);

    connect(ui->hatLeft,  &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_hat);
    connect(ui->hatLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->hatRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_hat);
    connect(ui->hatRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);

    connect(ui->hairColorLeft,  &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_haircolor);
    connect(ui->hairColorLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->hairColorRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_haircolor);
    connect(ui->hairColorRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);

    connect(ui->pantsColorLeft,  &QPushButton::clicked, ui->characterPreview, &CharacterPreview::prev_pantscolor);
    connect(ui->pantsColorLeft, &QPushButton::clicked, this, &MainWindow::left_arrow_sound);
    connect(ui->pantsColorRight, &QPushButton::clicked, ui->characterPreview, &CharacterPreview::next_pantscolor);
    connect(ui->pantsColorRight, &QPushButton::clicked, this, &MainWindow::right_arrow_sound);
}

bool MainWindow::has_exited() { return exited; }

void MainWindow::closeEvent(QCloseEvent* event){ 
    if(!game_started) {
        exited = true;
    }
    event->accept();
}

void MainWindow::on_submitUsernameButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);

    username = ui->usernameBox->text().toStdString();
    if(username.empty()) {
        QMessageBox::warning(this, "Error", "Inserte un nombre válido.");
        return;
    }
    
    ClientMessage msg{};
    msg.type = ActionType::USERNAME;
    msg.player_name = username;
    msg.player_name_len = username.length();

    commands.push(msg);

    timer->start(20);
}

void MainWindow::on_createButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);
    customization_menu(MenuStyle::CREATE);
}

void MainWindow::on_continueButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);

    ClientMessage msg;
    msg.type = ActionType::LIST_GAMES;

    commands.push(msg);
    
    timer->start(20);
    ui->stackedWidget->setCurrentIndex(CONTINUE);
}

void MainWindow::on_joinButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);
    ui->stackedWidget->setCurrentIndex(JOIN);
}

void MainWindow::on_exitButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);

    exited = true;
    this->close();
}

void MainWindow::on_submitCodeButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);
    std::string code = ui->codeBox->text().toStdString();
    /*
    if (code.length() != 4){
        QMessageBox::warning(this, "Error", "Inserte un codigo de 4 valores");
        return;
    }
    */
    this->join_code = code;

    // en realidad habría que hacer esto:
    // enviar input por receiver a servidor
    // obtener respuesta
    // si es valido ui->stackedWidget->setCurrentIndex(CUSTOMIZATION_CREATE);
    // pero de momento:

    customization_menu(MenuStyle::JOIN);
}

void MainWindow::on_startCreateButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);
    ClientMessage msg;
    
    msg.player_name = username;
    
    if (style == MenuStyle::CREATE){
        msg.type = ActionType::CREATE_GAME;
        
        msg.game_name = ui->farmNameEdit->text().trimmed().toStdString();   
        if(msg.game_name.empty()){
            QMessageBox::warning(this, "Error", "Inserte un nombre de granja");
            return;
        }

        msg.game_name_len = msg.game_name.size();
    } else {
        msg.type = ActionType::JOIN_GAME;

        msg.game_code = join_code;
    }

    msg.player_name_len = msg.player_name.size();
    msg.appearance = ui->characterPreview->get_appearance();
    
    commands.push(msg);
    
    ui->startCreateButton->setEnabled(false);
    timer->start(20);
}

void MainWindow::backButton_clicked(){
    audio_master.play_effect(SOUND_CLICKED);
    ui->stackedWidget->setCurrentIndex(MAIN);
}

void MainWindow::timer_create_response() {
    ServerMessage res;

    if(!responses.try_pop(res)){
        return;
    }
    timer->stop();
    
    if(res.type == MessageType::ERROR){
        if (style == MenuStyle::JOIN) {
            QMessageBox::warning(this, "Error", "No se pudo unir. Posible código invalido.");
            ui->stackedWidget->setCurrentIndex(JOIN);
        } else if (style == MenuStyle::CREATE) {
            QMessageBox::warning(this, "Error", "No se pudo crear la partida");
        } else {
            QMessageBox::warning(this, "Error", "No se pudo procesar el pedido.");
        }

        audio_master.play_effect(SOUND_ERROR);
        ui->startCreateButton->setEnabled(true);

    } else if (res.type == MessageType::USERNAME) {    
        ui->usernameLabel->setText(QString::fromStdString(username));
        ui->stackedWidget->setCurrentIndex(MAIN);

    } else if (res.type == MessageType::GAMES_LIST) {
        if(res.games.empty()){
            audio_master.play_effect(SOUND_INFO);
            QMessageBox::information(this, "Aviso", "No hay partidas ya jugadas.");
        } else {
            list_games(res);
        }

    } else {
        audio_master.play_effect(SOUND_INTO_GAME);
        std::cout << res.game_code << std::endl;
        game_started = true;
        this->close();
    }
}

void MainWindow::customization_menu(MenuStyle new_style) {
    style = new_style;
    bool if_create = (new_style == MenuStyle::CREATE);

    ui->farmNameEdit->setVisible(if_create);
    ui->farmNameLabel->setVisible(if_create);
    ui->stackedWidget->setCurrentIndex(CUSTOM_CREATE);
}

void MainWindow::list_games(const ServerMessage& res) {
    // limpio el layout por tema duplicados
    QLayoutItem* item;
    while((item = ui->continueVLayout->takeAt(0)) != nullptr){
        if(QWidget* widget = item->widget())
            delete widget;
        delete item;
    }


    for(const GameInfoForMenu& game : res.games) {
        QWidget* gameWidget = new QWidget(ui->scrollAreaWidgetContents);
        QHBoxLayout* gameBox = new QHBoxLayout(gameWidget);
        
        CharacterPreview* appearance = new CharacterPreview(gameWidget);
        appearance->set_appearance(game.appearance);

        QLabel* game_name = new QLabel(QString::fromStdString(game.game_name), gameWidget);
        QLabel* owner_name = new QLabel(QString::fromStdString(game.owner_name), gameWidget);
        
        QString multiplayer = (game.multiplayer ? "Multiplayer" : "Singleplayer");
        QLabel* multiplayer_info = new QLabel(multiplayer, gameWidget);

        QPushButton* joinGameButton = new QPushButton("Ingresar", gameWidget);
        joinGameButton->setFixedSize(50, 35);

        gameBox->addWidget(appearance);
        gameBox->addWidget(game_name);
        gameBox->addWidget(owner_name);
        gameBox->addWidget(multiplayer_info);
        gameBox->addWidget(joinGameButton);
        
        std::string code = game.game_code;
        CharacterAppearance player_appearance = game.appearance;
        connect(joinGameButton, &QPushButton::clicked, this, 
            [code, player_appearance, this](){ continue_game(code, player_appearance); });

        ui->continueVLayout->addWidget(gameWidget);
    }

    ui->continueVLayout->addSpacerItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));
}

void MainWindow::continue_game(const std::string& code, const CharacterAppearance& appearance){
    ClientMessage msg{};

    msg.type = ActionType::JOIN_GAME;
    msg.game_code = code;
    msg.player_name = username;
    msg.player_name_len = username.size();
    msg.appearance = appearance;

    commands.push(msg);
    timer->start(20);
}

void MainWindow::left_arrow_sound(){
    audio_master.play_effect(SOUND_ARROW_BACK);
}

void MainWindow::right_arrow_sound(){
    audio_master.play_effect(SOUND_ARROW_FRONT);
}

MainWindow::~MainWindow() { delete ui; }