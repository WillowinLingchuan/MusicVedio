#include "MusicEngine.h"
#include "MainWindow.h"
#include <QDebug>
#include <QSettings>
#include <QMediaPlayer>
#include <QtCore/qglobal.h>
#include<QDir>
#include<QDateTime>

MusicEngine::MusicEngine(QObject *parent)
    : QObject(parent),
      m_timer(new QTimer(this))
{
    QSettings config("MyAudio","Config");
        m_lastpos=config.value("lastpos",0).toLongLong();//本地永久存储，关闭打开程序自动播放上一次进度

        m_audioBuffer.clear();//清除当前缓存

        if(m_lastindex < 0 || m_lastindex >= m_musicList.size())//检测本地下标是否越界
            {
                m_lastindex = 0;
                config.setValue("lastIndex", 0);
                config.sync();
            }

        connect(&m_player,&QMediaPlayer::positionChanged,this,[=](qint64 x){
                m_lastpos = x;
                //emit progressUpdated(x, m_player.duration());
                if(m_musicList[m_lastindex].isRecordClip)
                    {
                        QString curPlayPath = m_musicList[m_lastindex].path;
                        QSettings clipCfg("MyAudio", "ClipTime");
                        qint64 clipStart = clipCfg.value(curPlayPath + "_start", 0).toLongLong();
                        qint64 clipEnd = clipCfg.value(curPlayPath + "_end", -1).toLongLong();
                        // 位置修正：当前位置低于录制起点时，跳转回去（无x>0限制）
                        if(clipStart > 0 && x < clipStart)
                        {
                            m_player.setPosition(clipStart);
                            qDebug() << "[位置修正] 从" << x << "ms跳转到录制起点" << clipStart << "ms";
                        }
                        if(clipEnd > 0 && x >= clipEnd)
                        {
                            m_player.pause();
                            qDebug() << "到达录音截取终点，自动暂停";
                        }
                        return; // 录音不保存全局进度
                    }

                if(firstload)   // 初始化阶段直接返回，不写配置
                    return;

                QSettings cfg("MyAudio","Config");
                cfg.setValue("lastpos", m_lastpos);//实时保存进度
                cfg.sync();//强制保存
            });
        connect(&m_player, &QMediaPlayer::mediaStatusChanged, this, [=](QMediaPlayer::MediaStatus status)
        {
            // 仅在媒体加载完成时处理进度跳转
            qDebug()<<"当前全局下标："<<m_lastindex;
            if(m_lastindex>=0&&m_lastindex<m_musicList.size()) qDebug()<<"当前歌曲状态isRecord"<<m_musicList[m_lastindex].isRecordClip;

            if(status != QMediaPlayer::LoadedMedia)
                return;

            // 下标越界保护
            if(m_lastindex < 0 || m_lastindex >= m_musicList.size())
            {
                m_player.play();
                firstload = false;
                return;
            }

            // 取出当前播放歌曲元数据
            const SongInfo& curSong = m_musicList[m_lastindex];
            QString curPath = curSong.path;
            qDebug() << "[媒体加载完成] 当前播放路径：" << curPath;

            // ========== 分支1：当前是录制片段 ==========
            if(curSong.isRecordClip)
            {
                qDebug() << "[识别为录音片段]";
                QSettings clipCfg("MyAudio", "ClipTime");
                qint64 clipStart = clipCfg.value(curPath + "_start", 0).toLongLong();
                qint64 clipEnd = clipCfg.value(curPath + "_end", -1).toLongLong();
                qDebug() << "[录音参数] 起点=" << clipStart << "ms 终点=" << clipEnd << "ms";

                // 播放器正在播放(PlayingState)：先暂停→再seek→立即恢复播放
                // Qt QMediaPlayer: setPosition只在PausedState下可靠，必须先play再pause才能进入PausedState
                m_player.pause();  // Playing→Paused（可靠，因为play(filePath)已调用play()）
                if(clipStart > 0)
                {
                    m_player.setPosition(clipStart);  // PausedState下seek（最可靠）
                    qDebug() << "[跳转] 定位到录制起点：" << clipStart;
                    m_player.play();  // 立即从clipStart恢复播放，无需延时
                    QTimer::singleShot(200, this, [=](){
                        m_player.setPosition(clipStart);  // 兜底加固
                        qDebug() << "[兜底跳转] 加固定位起点";
                    });
                }
                else
                {
                    m_player.play();  // 起点为0，直接播放
                }
                m_isPaused = true;
                firstload = false;
                return;  // 不落入普通歌曲分支
            }

            // ========== 分支2：普通本地歌曲 ==========
            qDebug() << "[识别为普通歌曲]";
            qint64 totalDur = m_player.duration();
            // 读取全局保存的历史播放进度
            if(m_lastpos > 0 && m_lastpos < totalDur)
            {
                QTimer::singleShot(100, this, [=](){
                    m_player.setPosition(m_lastpos);
                    qDebug() << "[普通歌曲恢复历史进度] pos=" << m_lastpos;
                });
            }
            m_player.play();
            m_isPaused = true;
            firstload = false;
        });



        m_player.setVolume(50);
        if(!m_musicList.isEmpty()&&m_lastindex>=0&&m_lastindex<m_musicList.size()) this->play(m_musicList[m_lastindex].path);

        this->setRate(1.0);//初始化配置，仅在程序打开时起效

        m_lastpos=config.value("lastpos",0).toLongLong();//播放进度从本地读取，避免被setMeida时覆盖

        connect(&m_player, SIGNAL(durationChanged(qint64)), this, SLOT(onDurationChanged(qint64)));

        connect(&m_player, SIGNAL(tick(qint64)), this, SLOT(onTick(qint64)));

        m_timer->setInterval(100);

        connect(m_timer, &QTimer::timeout,
                    this, &MusicEngine::onTimeout);

        QString recordDir = QString("D:\\Training\\MyMusic-A.1.3\\record");//保存录制音频的起止时间功能
        QDir dir(recordDir);
        if(dir.exists())
        {
            QStringList filter;
            filter << "*.mp3" << "*.wav" << "*.flac";
            dir.setNameFilters(filter);
            QFileInfoList fileList = dir.entryInfoList(QDir::Files);
            for(auto &info : fileList)
            {
                SongInfo song;
                song.path = info.absoluteFilePath();
                song.title = info.fileName();
                m_recordList.append(song);
            }
        }
    }
    MusicEngine::~MusicEngine(){
        QSettings config("MyAudio","Config");
            config.setValue("lastpos", m_lastpos);
            config.setValue("lastIndex", m_lastindex);}


void MusicEngine::LocalRecorderStart(){
    if(m_musicList.isEmpty() || m_lastindex < 0 || m_lastindex >= m_musicList.size()){
        return;
    }
    m_recorder = true;
    m_recStartPos = m_player.position();
    m_recordSourcePath = m_musicList[m_lastindex].path;
    qDebug()<<"开始本地录制,起始进度"<<m_recStartPos<<"ms";
}

// 停止录制：复制完整音频，保存片段起止时间
QString MusicEngine::LocalRecorderClose(){
    if(!m_recorder){
    }
    m_recorder = false;
    recEndPos = m_player.position();
    qint64 clipDuration = recEndPos - m_recStartPos;
    if(clipDuration <= 0){
        qDebug() << "录制时长无效";
    }

    // 创建录音文件夹
    QString savedir=QString("D:\\Training\\MyMusic-A.1.3\\record");
    QDir dir;
    if(!dir.exists(savedir)) dir.mkpath(savedir);

    QString timeName=QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QFileInfo srcInfo(m_recordSourcePath);
    QString outPath=QString("%1/%2.%3").arg(savedir).arg(timeName).arg(srcInfo.suffix());

    // 复制原音频文件
    bool copyOk = QFile::copy(m_recordSourcePath, outPath);
    if(!copyOk){
        qDebug() << "文件复制失败";
    }

    // 持久化保存该录音片段的起止时间
    QSettings clipCfg("MyAudio", "ClipTime");
    QString keyStart = outPath + "_start";
    QString keyEnd = outPath + "_end";
    clipCfg.setValue(keyStart, m_recStartPos);
    clipCfg.setValue(keyEnd, recEndPos);
    clipCfg.sync();

    // 加入播放列表
    QFileInfo info(outPath);

    SongInfo song;
    song.path = outPath;
    song.title = info.fileName();
    song.isRecordClip=true;
    m_recordList.append(song);
    m_musicList.append(song);
    qDebug()<<"片段录制完成"<<outPath<<" 时长:"<<clipDuration/1000<<"秒";

    return outPath;
    m_recStartPos = 0;
    m_recordSourcePath.clear();//清楚缓存
}


QList<SongInfo> MusicEngine::RecorderList()//另存录制文件
{

    return m_recordList;
}
void MusicEngine::setRate(float x){
    float rate;
    rate=x;
    if(x<0.5) rate=0.5;
    m_player.setPlaybackRate(rate);
    qDebug()<<"当前倍速："<<rate<<endl;
}

void MusicEngine::play(const QString &filePath)
{
    m_currentPath = filePath;
    m_player.setMedia(QUrl::fromLocalFile(filePath));//获取路径，创造播放
    emit playingStateChanged(true);
    //emit durationChanged(m_duration);
    emit positionChanged(0);
    m_timer->start(); //启动定时器
    m_player.play();  // 所有歌曲统一调用play()，录音片段在mediaStatusChanged中处理跳转
}

void MusicEngine::play()
{
    m_player.setPosition(m_lastpos); //恢复上次进度
    m_player.play();
    emit playingStateChanged(true);
    m_timer->start(); //启动定时器
}

void MusicEngine::pause()
{
    m_player.pause();
    m_timer->stop();
    emit playingStateChanged(false);
}

void MusicEngine::setPosition(qint64 ms)
{
    m_player.setPosition(ms);
    emit positionChanged(ms);
}
void MusicEngine::onDurationChanged(qint64 dur)
{
    m_duration = dur;
       if(m_lastindex >= 0 && m_lastindex < m_musicList.size()
          && !m_musicList[m_lastindex].isRecordClip)  // ← 用 isRecordClip 标志判断，不再依赖路径匹配
       {
           QString curPath = m_musicList[m_lastindex].path;
           if(!curPath.contains("\\record\\") && !curPath.contains("/record/"))
           {
               if(m_lastpos > 0 && m_lastpos < m_duration)
                   m_player.setPosition(m_lastpos);
           }
       }
       emit durationChanged(dur);
//    m_duration = dur;
//    QString curPath = m_musicList[m_lastindex].path;
//    if(!curPath.contains("\\record\\") && !curPath.contains("/record/"))
//    {
//        if(m_lastpos > 0 && m_lastpos < m_duration)
//        {
//            m_player.setPosition(m_lastpos);
//       }
//   }
//    emit durationChanged(dur);
}

void MusicEngine::onTick(qint64 pos)
{
    emit positionChanged(pos);
}

void MusicEngine::setVolume(int volume)
{
    m_player.setVolume(volume);
}

void MusicEngine::onTimeout()
{
    qint64 pos = m_player.position();

    emit positionChanged(pos);
}
