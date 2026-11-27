#ifndef MUSICENGINE_H
#define MUSICENGINE_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <QMediaPlayer>
#include <QtCore/qglobal.h>
#include "MainWindow.h"
#include<songinfo.h>
#include<QFile>

class MusicEngine : public QObject
{
    Q_OBJECT
public:
    explicit MusicEngine(QObject *parent = 0);

    QMediaPlayer m_player;
    QList<SongInfo> m_musicList;//本地播放列表
    QList<SongInfo> oringinList;


    QList<SongInfo> m_recordList;//录制文件播放目录
    QString m_recordSourcePath;//录制文件来源路径
    bool firstload=true;//

    bool m_recorder=false;
    int m_lastindex=0;
    qint64 m_lastpos=0;
    qint64 m_recStartPos=0;
    qint64 recEndPos=0;



    QVector<char> m_audioBuffer;
    bool WriteWavHeader(QFile &file,quint32 dataSize);//标准wav文件头
    ~MusicEngine() override;

private:
    QString m_currentPath;

    QTimer *m_timer; //模拟播放定时器
    qint64 m_duration; //总时长
    qint64 m_position; //当前位置

    float m_rate;

    bool m_isPaused;

signals:
    // —— 引擎通知 UI ——
    void positionChanged(qint64 ms); //播放进度
    void durationChanged(qint64 ms); //歌曲总时长
    void playingStateChanged(bool isPlaying); //是否正在播放
    void error(const QString &msg); //错误信息
    void progressUpdated(qint64 current, qint64 total); //更新进度条

public slots:
    // —— UI 命令引擎 ——
    void play(const QString &filePath);
    void play();
    void pause();
    void setPosition(qint64 ms); //拖动进度条
    void setVolume(int volume); //0~100
    void onDurationChanged(qint64 dur);
    void onTick(qint64 pos);
    void LocalRecorderStart();
    QString LocalRecorderClose();
    QList<SongInfo> RecorderList();
    void setRate(float x);

private slots:
    void onTimeout(); //定时器槽函数，模拟进度更新
};

#endif // MUSICENGINE_H
