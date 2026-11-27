#include "MainWindow.h"
#include "MusicEngine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTime>
#include <QFileDialog>
#include <QFileInfo>
#include <QDirIterator>
#include <QMediaPlayer>
#include <QtCore/qglobal.h>
#include<QComboBox>
#include<QMessageBox>
#include<QShortcut>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_isPlaying(false),
      m_isbeginning(false),
      m_sliderDragging(false)
{
    setupUI();

    listModel = new QStringListModel(this);
    listView->setModel(listModel);

    engine = new MusicEngine(this);
    space= new QShortcut(QKeySequence(Qt::Key_Space),this);

    m_list = 1;

    qsrand(QTime(0, 0, 0).secsTo(QTime::currentTime()));

    connect(space,&QShortcut::activated,this,&MainWindow::onPlayClicked);

    // 按钮 -> 引擎
    connect(playBtn, SIGNAL(clicked()), this, SLOT(onPlayClicked()));
    connect(prevBtn, SIGNAL(clicked()), this, SLOT(onPrevClicked()));
    connect(nextBtn, SIGNAL(clicked()), this, SLOT(onNextClicked()));
    connect(listBtn, SIGNAL(clicked()), this, SLOT(onListClicked()));
    connect(progressSlider, SIGNAL(sliderMoved(int)),
            this, SLOT(onSliderMoved(int)));
    connect(progressSlider, SIGNAL(sliderReleased()),
            this, SLOT(onSliderReleased()));
    connect(addFileBtn, SIGNAL(clicked()), this, SLOT(onAddFilesClicked()));
    connect(addFolderBtn, SIGNAL(clicked()), this, SLOT(onAddFolderClicked()));
    connect(removeBtn, SIGNAL(clicked()), this, SLOT(onRemoveClicked()));
    connect(listView, SIGNAL(doubleClicked(const QModelIndex &)),
                this, SLOT(onSongDoubleClicked(const QModelIndex &)));
    connect(volumeSlider, SIGNAL(valueChanged(int)), this, SLOT(onVolumeChanged(int)));
    engine->setVolume(volumeSlider->value());


    connect(speedbox,SIGNAL(currentIndexChanged(int)),this,SLOT(onRateChanged(int)));//倍速切换
    connect(backbox,SIGNAL(currentIndexChanged(int)),this,SLOT(onThemeChanged(int)));//主题切换



    connect(&engine->m_player,
                &QMediaPlayer::mediaStatusChanged,
                this,
                [=](QMediaPlayer::MediaStatus status)
        {
            if (status == QMediaPlayer::EndOfMedia)
            {
                onNextClicked();
            }
        });
    connect(recbtn1,SIGNAL(clicked(bool)),this,SLOT(onRecordClicked(bool)));
    connect(recbtn2,SIGNAL(clicked(bool)),this,SLOT(onRecordClose(bool)));

    // 引擎 -> UI
    connect(engine, SIGNAL(positionChanged(qint64)),
            this, SLOT(onPositionChanged(qint64)));
    connect(engine, SIGNAL(durationChanged(qint64)),
            this, SLOT(onDurationChanged(qint64)));
    connect(engine, SIGNAL(playingStateChanged(bool)),
            this, SLOT(setPlayState(bool)));

    loadLocalLiast();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    setWindowTitle("本地音乐播放器");
    setFixedSize(1000, 800);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    // 背景
    bgLabel = new QLabel(central);
    bgLabel->setGeometry(0, 0, 1000, 800);
    bgLabel->setStyleSheet(
        "background-image: url(:/musicbackground-0.jpg);"
        "background-repeat: no-repeat;"
        "background-position: center;"
        "background-size: cover;"
    );

    // 按钮
    listBtn = new QPushButton(central);
    prevBtn = new QPushButton(central);
    playBtn = new QPushButton(central);
    nextBtn = new QPushButton(central);

    listBtn->setIcon(QIcon(":/order.png"));
    prevBtn->setIcon(QIcon(":/prev.png"));
    playBtn->setIcon(QIcon(":/stop.png"));
    nextBtn->setIcon(QIcon(":/next.png"));

    listBtn->setFixedSize(60, 60);
    prevBtn->setFixedSize(60, 60);
    playBtn->setFixedSize(80, 80);
    nextBtn->setFixedSize(60, 60);


    QString btnStyle = "QPushButton { border: none; }";
    listBtn->setStyleSheet(btnStyle);
    prevBtn->setStyleSheet(btnStyle);
    playBtn->setStyleSheet(btnStyle);
    nextBtn->setStyleSheet(btnStyle);

    addFileBtn = new QPushButton("添加文件", central);
    addFolderBtn = new QPushButton("添加文件夹", central);
    removeBtn = new QPushButton("删除选中", central);
    recbtn1=new QPushButton("开始录制",central);
    recbtn2=new QPushButton("停止录制",central);

    //歌单列表
    listView = new QListView(central);
    listView->setStyleSheet(
        "QListView {"
        "background: rgba(255,255,255,80);"
        "border-radius: 6px;"
        "}"
    );

    //进度条
    progressSlider = new QSlider(Qt::Horizontal, central);

    curTimeLabel  = new QLabel("00:00", central);

    totalTimeLabel = new QLabel("00:00", central);

    titleLabel = new QLabel("未播放歌曲", central);

    progressSlider->setStyleSheet(
        "QSlider::groove:horizontal {"
        "height:6px; background:#999; border-radius:3px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "background:#3498db; border-radius:3px;"
        "}"
        "QSlider::handle:horizontal {"
        "width:14px; margin:-4px 0; background:#fff; border-radius:7px;"
        "}"
    );

    titleLabel->setStyleSheet("color:black; font-size:16px; font-weight:bold;");
    curTimeLabel->setStyleSheet("color:black;");
    totalTimeLabel->setStyleSheet("color:black;");

    //音量滑块
    volumeLabel = new QLabel("音量：50%", central);
    volumeLabel->setStyleSheet("color: black; font-size: 16px;");
    volumeSlider = new QSlider(Qt::Horizontal, central);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(50);
    volumeSlider->setFixedWidth(200);

    volumeSlider->setStyleSheet(progressSlider->styleSheet());

    rateLabel=new QLabel("倍速：");//倍速
    speedbox=new QComboBox(this);
    speedbox->addItems({"0.5倍","1.0倍","1.5倍","2.0倍"});
    speedbox->setCurrentIndex(1);


    backbox=new QComboBox(this);
    themeLabel=new QLabel("主题：");
    backbox->addItems({"淡雅","温暖","欢快","黑暗"});
    backbox->setCurrentIndex(0);//默认主题为蓝色

    //布局
    QHBoxLayout *mainLayout = new QHBoxLayout(central);

    //左侧按键
    QVBoxLayout *leftLayout = new QVBoxLayout();
    leftLayout->addWidget(titleLabel);
    leftLayout->addWidget(progressSlider);
    leftLayout->addWidget(curTimeLabel);
    leftLayout->addWidget(totalTimeLabel);

    QHBoxLayout *recBtn=new QHBoxLayout();
    recBtn->addWidget(recbtn1);
    recBtn->addWidget(recbtn2);


    QHBoxLayout *ctrlLayout = new QHBoxLayout();
    ctrlLayout->addWidget(listBtn);
    ctrlLayout->addWidget(prevBtn);
    ctrlLayout->addWidget(playBtn);
    ctrlLayout->addWidget(nextBtn);
    leftLayout->addLayout(ctrlLayout);

    leftLayout->addSpacing(20);
    leftLayout->addWidget(addFileBtn);
    leftLayout->addWidget(addFolderBtn);
    leftLayout->addWidget(removeBtn);
    leftLayout->addStretch();

    leftLayout->addLayout(recBtn);

    QHBoxLayout *volLay = new QHBoxLayout();
    volLay->addStretch();
    volLay->addWidget(volumeLabel);
    volLay->addSpacing(10);
    volLay->addWidget(volumeSlider);
    volLay->addStretch();
    leftLayout->addLayout(volLay);
    leftLayout->addStretch();


    QHBoxLayout *rate=new QHBoxLayout();
    rate->addStretch();
    rate->addWidget(rateLabel);
    rate->addSpacing(1);
    rate->addWidget(speedbox);
    rate->addStretch();
    leftLayout->addLayout(rate);
    leftLayout->addStretch();

     QHBoxLayout *back=new QHBoxLayout();
     back->addStretch();
     back->addWidget(themeLabel);
     back->addSpacing(1);
     back->addWidget(backbox);
     back->addStretch();
     leftLayout->addLayout(back);
     leftLayout->addStretch();


    //右侧歌单
     listLabel = new QLabel("播放列表", central);
     listLabel->setStyleSheet("color: black;");

    QVBoxLayout *rightLayout = new QVBoxLayout();
    rightLayout->addWidget(listLabel);
    rightLayout->addWidget(listView);

    mainLayout->addLayout(leftLayout, 1);
    mainLayout->addLayout(rightLayout, 1);
}

int randomInRange(int low, int high)
{
    if (low > high) qSwap(low, high);

    return qrand() % (high - low + 1) + low;
}

// ================== Slots ==================
void MainWindow::onThemeChanged(int value)
{
    switch (value)
    {
    case 0:
        bgLabel->setStyleSheet(
            "background-image: url(:/musicbackground-0.jpg);"
            "background-repeat: no-repeat;"
            "background-position: center;"
            "background-size: cover;"
        );

        titleLabel->setStyleSheet("color: black; font-size: 16px; font-weight: bold;");
        curTimeLabel->setStyleSheet("color: black;");
        totalTimeLabel->setStyleSheet("color: black;");
        listLabel->setStyleSheet("color: black;");
        rateLabel->setStyleSheet("color: black;");
        themeLabel->setStyleSheet("color: black;");

        break;
    case 1:
        bgLabel->setStyleSheet(
            "background-image: url(:/musicbackground-1.jpg);"
            "background-repeat: no-repeat;"
            "background-position: center;"
            "background-size: cover;"
        );

        titleLabel->setStyleSheet("color: black; font-size: 16px; font-weight: bold;");
        curTimeLabel->setStyleSheet("color: black;");
        totalTimeLabel->setStyleSheet("color: black;");
        listLabel->setStyleSheet("color: black;");
        rateLabel->setStyleSheet("color: black;");
        themeLabel->setStyleSheet("color: black;");

        break;
    case 2:
        bgLabel->setStyleSheet(
            "background-image: url(:/musicbackground-2.jpg);"
            "background-repeat: no-repeat;"
            "background-position: center;"
            "background-size: cover;"
        );

        titleLabel->setStyleSheet("color: black; font-size: 16px; font-weight: bold;");
        curTimeLabel->setStyleSheet("color: black;");
        totalTimeLabel->setStyleSheet("color: black;");
        listLabel->setStyleSheet("color: black;");
        rateLabel->setStyleSheet("color: black;");
        themeLabel->setStyleSheet("color: black;");

        break;
    case 3:
        bgLabel->setStyleSheet(
            "background-image: url(:/musicbackground-3.jpg);"
            "background-repeat: no-repeat;"
            "background-position: center;"
            "background-size: cover;"
        );

        titleLabel->setStyleSheet("color:white; font-size:16px; font-weight:bold;");
        curTimeLabel->setStyleSheet("color:white;");
        totalTimeLabel->setStyleSheet("color:white;");
        listLabel->setStyleSheet("color:white;");
        rateLabel->setStyleSheet("color: white;");
        themeLabel->setStyleSheet("color: white;");

        break;
    }
}
void MainWindow::onPlayClicked()
{
    if (m_isbeginning)
    {   engine->m_lastindex = order;
        if (m_isPlaying)
        {
            engine->pause();
            playBtn->setIcon(QIcon(":/stop.png"));
            m_isPlaying = false;
            engine->m_lastindex=order;
        }
        else
        {
            engine->play();
            playBtn->setIcon(QIcon(":/play.png"));
            m_isPlaying = true;
        }
    }
}

void MainWindow::onPrevClicked()
{
    if (m_isbeginning)
    {
        if (m_list % 3 == 1)
        {
            if(order > 0)
            {
                order -= 1;
            }
            else
            {
                order = size - 1;
            }

            titleLabel->setText(playlist.at(order).title);
            engine->play(playlist.at(order).path);
        }
        else if (m_list % 3 == 2)
        {
            titleLabel->setText(playlist.at(order).title);
            engine->play(playlist.at(order).path);
        }
        else
        {
            int temp = order;

            while (temp == order)
            {
                order = randomInRange(0, size - 1);
            }

            titleLabel->setText(playlist.at(order).title);
            engine->play(playlist.at(order).path);
        }
    }
    engine->m_lastindex = order;
}

void MainWindow::onNextClicked()
{
    if (m_isbeginning)
    {
        if (m_list % 3 == 1)
        {
            if(order < size - 1)
            {
                order += 1;
            }
            else
            {
                order = 0;
            }

            titleLabel->setText(playlist.at(order).title);
            engine->play(playlist.at(order).path);
        }
        else if (m_list % 3 == 2)
        {
            titleLabel->setText(playlist.at(order).title);
            engine->play(playlist.at(order).path);
        }
        else
        {
            int temp = order;

            while (temp == order)
            {
                order = randomInRange(0, size - 1);
            }

            titleLabel->setText(playlist.at(order).title);
            engine->play(playlist.at(order).path);
        }
    }
    engine->m_lastindex=order;
}

void MainWindow::onListClicked()
{
    if (m_isbeginning)
    {
        m_list++;

        if (m_list % 3 == 1)
        {
            listBtn->setIcon(QIcon(":/order.png"));
        }
        else if (m_list % 3 == 2)
        {
            listBtn->setIcon(QIcon(":/only.png"));
        }
        else
        {
            listBtn->setIcon(QIcon(":/random.png"));
        }
    }
}

void MainWindow::onSliderMoved(int value)
{
    if (m_isbeginning)
    {
        m_sliderDragging = true;

        QTime currentTime(0, (value / 60000) % 60, (value / 1000) % 60);
        curTimeLabel->setText(currentTime.toString("mm:ss"));

        progressSlider->setValue(value);
    }
}

void MainWindow::onSliderReleased()
{
    if (m_isbeginning)
    {
        //拖动结束,一次性跳转
        engine->setPosition(progressSlider->value());

        m_sliderDragging = false; //清除拖动标记
    }
}

void MainWindow::onPositionChanged(qint64 pos)
{
    if (order < 0 || order >= playlist.size()) return;

    //如果正在拖动，不更新滑块位置（防止抖动）
        if (!m_sliderDragging) {
            progressSlider->setValue(pos);
        }

    //时间显示始终更新
    QTime currentTime(0, (pos / 60000) % 60, (pos / 1000) % 60);
    curTimeLabel->setText(currentTime.toString("mm:ss"));
}

void MainWindow::onDurationChanged(qint64 dur)
{
    if (order < 0 || order >= playlist.size()) return;
    
    playlist[order].duration = dur;
        
    progressSlider->setRange(0, dur);
    QTime totalTime(0, (dur / 60000) % 60, (dur / 1000) % 60);
    totalTimeLabel->setText(totalTime.toString("mm:ss"));
}

void MainWindow::onVolumeChanged(int value)
{
    //更新音量文字显示
    volumeLabel->setText(QString("音量：%1%").arg(value));

    //通知引擎调整音量（队友需要实现MusicEngine::setVolume）
    engine->setVolume(value);
}
void MainWindow::onRateChanged(int value){
    engine->setRate(speedval[value]);
}

void MainWindow::onAddFilesClicked()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        "选择音乐文件",
        QDir::homePath(),
        "音乐文件 (*.mp3 *.wav *.flac *.ogg)"
    );

    if(files.isEmpty()) return;

    foreach (const QString &path, files) {
        QFileInfo info(path);


        QString localdir="D:\\Training\\MusicVideo\\MyMusic\\res";//同步配置到本地音频文件夹，使得播放列表永久存在
        QDir dir;
        if(!dir.exists(localdir)) dir.mkpath(localdir);
        QFileInfo srcInfo(path);
        QString outPath = localdir + "/" + info.fileName();
        if (QFile::exists(outPath)) {
                    qDebug() << "文件已存在，跳过复制：" << outPath;
                }else{
        bool copyOk = QFile::copy(path, outPath);
        if(!copyOk){
            qDebug() << "文件复制失败";
            return;
        }
        else{
            qDebug()<<"文件复制成功,保存路径:"<<outPath<<endl;
        }
    }
        SongInfo song;
                song.path = outPath;
                song.title = info.baseName();

        playlist.append(song);
        engine->m_musicList.append(song);
        listModel->insertRow(listModel->rowCount());
        listModel->setData(
            listModel->index(listModel->rowCount() - 1),
            song.title
        );
    }
}

void MainWindow::onAddFolderClicked()
{
    QString dir = QFileDialog::getExistingDirectory(
        this,
        "选择文件夹",
        QDir::homePath()
    );

    if (dir.isEmpty())
        return;

    QDirIterator it(dir,
        QStringList() << "*.mp3" << "*.wav" << "*.flac" << "*.ogg",
        QDir::Files,
        QDirIterator::Subdirectories
    );

    while (it.hasNext()) {
        QString path = it.next();
        QFileInfo info(path);

        QString localdir="D:\\Training\\MusicVideo\\MyMusic\\res";//同步配置到本地音频文件夹，使得播放列表永久存在
        QDir dir;
        if(!dir.exists(localdir)) dir.mkpath(localdir);
        QFileInfo srcInfo(path);
        QString outPath = localdir + "/" + info.fileName();
        if (QFile::exists(outPath)) {
                    qDebug() << "文件已存在，跳过复制：" << outPath;
                }else{
        bool copyOk = QFile::copy(path, outPath);
        if(!copyOk){
            qDebug() << "文件复制失败";
            return;
        }
        else{
            qDebug()<<"文件复制成功,保存路径:"<<outPath<<endl;
        }
    }
        SongInfo song;
                song.path = outPath;
                song.title = info.baseName();

        playlist.append(song);
        engine->m_musicList.append(song);
        listModel->insertRow(listModel->rowCount());
        listModel->setData(
            listModel->index(listModel->rowCount() - 1),
            song.title
        );
    }
}



void MainWindow::onRemoveClicked()
{
    //获取当前选中的索引
    QModelIndex index = listView->currentIndex();
    if (!index.isValid())
        return; //没选中任何项，直接返回

    int row = index.row();
    QString delPath=playlist[row].path;
    //先从Model删除（界面）
    listModel->removeRow(row);

    //再从数据源删除（内存）
    playlist.removeAt(row);
    //从本地删除
    QFile delfile(delPath);
    if(delfile.exists()) delfile.remove();


    //修改后续索引
    if (row < order)
    {
        order--;
        size--;
    }
    else if (row == order)
    {
        order--;
        size--;

        if (size == 0)
        {
            titleLabel->setText("未播放歌曲");

            emit engine->positionChanged(0);
            emit engine->durationChanged(0);

            engine->pause();

            return;
        }

        onNextClicked();
    }
    else
    {
        size--;
    }
}

void MainWindow::onSongDoubleClicked(const QModelIndex &index)
{
    int row = index.row();
    if (row < 0 || row >= playlist.size())
        return;
    
    order = row;
    engine->m_lastindex=order;
    size = playlist.size();

    const SongInfo &song = playlist.at(row);
    titleLabel->setText(song.title);
    curTimeLabel->setText("00:00");
    progressSlider->setValue(0);

    engine->play(song.path);

    musicFile = song.path;
    
    listView->setCurrentIndex(index);

    playBtn->setIcon(QIcon(":/play.png"));
    m_isbeginning = true;
    m_isPlaying = true;
}
void MainWindow::loadLocalLiast(){
    QString dirPath = "D:\\Training\\MusicVideo\\MyMusic\\res";
        QDir dir(dirPath);
        if(!dir.exists())
        {
            return;
        }

        QStringList filter={"*.mp3","*.wav","*.ogg","*.m4a"};
        dir.setNameFilters(filter);
        QFileInfoList allFile = dir.entryInfoList(QDir::Files);//检索合规文件

        QStringList existPaths;//去重，避免重复
        for(const auto& song : playlist)
        {
            existPaths.append(song.path);
        }

        for(const QFileInfo &file : allFile)//复用我的逻辑,进行文件夹歌曲判断
        {
            QString path = file.absoluteFilePath();
            // 重复歌曲直接跳过
            if(existPaths.contains(path))
            {
                continue;
            }

            QString suf = file.suffix().toLower();
            QStringList allow={"mp3","wav","ogg","m4a"};
            if(!allow.contains(suf))
                continue;

            SongInfo song;
            song.path = path;
            song.title = file.baseName();

            playlist.append(song);
            engine->m_musicList.append(song);
            engine->m_recordList.append(song);
            listModel->insertRow(listModel->rowCount());
            listModel->setData(listModel->index(listModel->rowCount() - 1), song.title);
            existPaths.append(path);
            qDebug() << "自动加载成功：" << song.title;
        }
        if(!playlist.isEmpty())
        {
            order = 0;
            size = playlist.size();
            m_isbeginning = true;
            titleLabel->setText(playlist[0].title);
        }
        else
        {

            order = 0;
            size = 0;
            m_isbeginning = false;// 文件夹无音乐，重置所有播放状态，避免空列表访问下标
            titleLabel->setText("未播放歌曲");
            progressSlider->setValue(0);
            curTimeLabel->setText("00:00");
            totalTimeLabel->setText("00:00");
        }

}
void MainWindow::onRecordClicked(bool){
    qDebug()<<"录制开始";
    engine->LocalRecorderStart();
}
void MainWindow::onRecordClose(bool){
    QString path=engine->LocalRecorderClose();
    quint64 starms=engine->m_recStartPos;

    QString text=QString("音频录制完成\n""录制起始：%1ms\n""文件保存路径:%2").arg(starms).arg(path);
    QMessageBox::information(this,"提示",text);
}

// ================== 给队友用的 ==================

void MainWindow::setSongTitle(const QString &title)
{
    titleLabel->setText(title);
}

void MainWindow::setPlayState(bool isPlaying)
{
    playBtn->setIcon(
        QIcon(isPlaying ? ":/images/pause.png" : ":/images/play.png")
    );
}
