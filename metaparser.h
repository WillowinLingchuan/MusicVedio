#ifndef METAPARSER_H
#define METAPARSER_H

#include<QString>
//负责云存储音频文件，包含名称，路径，当前进度
struct MusicMeta
{
    QString fileName;
    QString filePath;
    QString fileDuration;
    QString fileAuthor;
    
    
    
};


class MetaParser
{
public:
    MetaParser();
    
    static MusicMeta parseMeta(const QString& filePath);
};

#endif // METAPARSER_H
