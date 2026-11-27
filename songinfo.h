#ifndef SONGINFO_H
#define SONGINFO_H

#include <QString>

struct SongInfo
{
    QString path; //文件绝对路径
    QString title; //显示名称（文件名 or ID3 标题）
    qint64 duration; //音乐时长

    SongInfo();
    bool isRecordClip=false;
};

#endif // SONGINFO_H
