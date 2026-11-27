#include "metaparser.h"
#include<QFileInfo>

MetaParser::MetaParser()
{

}
MusicMeta MetaParser::parseMeta(const QString &filePath){
    QFileInfo fileInfo(filePath);
        MusicMeta meta;

        // 文件纯名称（不带后缀）
        meta.fileName = fileInfo.baseName();
        // 文件完整本地路径
        meta.filePath = filePath;

        meta.fileDuration = "00:00";

        return meta;
}
