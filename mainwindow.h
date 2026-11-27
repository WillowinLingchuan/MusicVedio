#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QSlider>
#include <QStringListModel>
#include <QListView>
#include <QMediaPlayer>
#include <QtCore/qglobal.h>
#include "SongInfo.h"
#include<QComboBox>
#include<QShortcut>

class MusicEngine;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();

    // ===== 给队友用的接口（引擎 -> UI）=====
    void setSongTitle(const QString &title);
    void setPlayState(bool isPlaying);

public slots:
    void onPlayClicked();
    void onPrevClicked();
    void onNextClicked();
    void onListClicked();

    void onRecordClicked(bool);
    void onRecordClose(bool);

    void onSliderMoved(int value);
    void onSliderReleased();

    void onVolumeChanged(int value);
    void onRateChanged(int value);
    void onThemeChanged(int value);

    void onAddFilesClicked(); //添加文件
    void onAddFolderClicked(); // 添加文件夹
    void onRemoveClicked(); // 删除选中歌曲
    void onSongDoubleClicked(const QModelIndex &index); // 双击播放

    // 来自引擎的信号
    void onPositionChanged(qint64 pos);
    void onDurationChanged(qint64 dur);
    void loadLocalLiast();

private:
    void setupUI();

private:
    QLabel *bgLabel;
    QLabel *titleLabel;

    QPushButton *prevBtn;
    QPushButton *playBtn;
    QPushButton *nextBtn;
    QPushButton *listBtn;
    QPushButton *addFileBtn;
    QPushButton *addFolderBtn;
    QPushButton *removeBtn;
    QComboBox *speedbox;
    QList<float> speedval={0.5,1.0,1.5,2.0};
    QComboBox *backbox;

    QSlider *progressSlider;

    QLabel *curTimeLabel;
    QLabel *totalTimeLabel;
    QLabel *themeLabel;
    QLabel *rateLabel;
    QLabel *recStart;
    QLabel *recClose;
    QLabel *listLabel;

    QPushButton *recbtn1;
    QPushButton *recbtn2;

    MusicEngine *engine;

    bool m_isbeginning;
    bool m_isPlaying;
    bool m_sliderDragging;
    
    int order;
    int size;
    int m_list;

    QListView *listView; //歌单列表
    QStringListModel *listModel; //显示用 Model
    QList<SongInfo> playlist; // 真实数据
    QString musicFile; //文件路径

    QSlider *volumeSlider; //音量滑块
    QLabel *volumeLabel; //音量文字提示


    QShortcut *space;
};

#endif // MAINWINDOW_H
