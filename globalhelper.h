#ifndef GLOBALHELPER_H
#define GLOBALHELPER_H

#include<QString>

class GlobalHelper//辅助判断文件格式
{
public:
    GlobalHelper();
    
    static bool isAudioFile(const QString &filepath);
        
};

#endif // GLOBALHELPER_H
