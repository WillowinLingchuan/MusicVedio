#include "globalhelper.h"
#include<QFileInfo>
#include<QStringList>

GlobalHelper::GlobalHelper()
{

}
bool GlobalHelper::isAudioFile(const QString &filepath){
    QFileInfo info(filepath);//导入文件路径
    QString suf=info.suffix().toLower();//后缀转为小写适配
    QStringList allow={"mp3","wav","ogg","m4a"};
    return allow.contains(suf);
                      

}
