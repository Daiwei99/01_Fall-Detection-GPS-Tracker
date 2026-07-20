#ifndef __COM_DEBUG_H__
#define __COM_DEBUG_H__
#include <string.h>

//开启调试功能，如果想要关闭，可以直接注释掉
#define DEBUG_ENABLE

#ifdef DEBUG_ENABLE

        // 在字符串的前面或后面添加字符串,等同于拼接字符串
        //__FILE__获取到的是当前文件路径，我们需要截取文件名部分
        //! #define FILE_NAME strchr(__FILE__, '\\') + 1  //string字符串库中提供了相关的函数用于处理字符串的截取操作,strchr函数用于从左边查找字符串中指定字符的指针，会返回字符的位置

        #define FILE_NAME strrchr(__FILE__, '\\') ? strrchr(__FILE__, '\\') + 1 : __FILE__  //strrchr函数用于从右边查找字符串中指定字符的指针，会返回字符的位置
        #define Debug_Printf(fmt, ...) printf("[%s:%d] " fmt, FILE_NAME, __LINE__, ##__VA_ARGS__)   
        #define Debug_Printfln(fmt, ...) printf("[%s:%d] " fmt "\n", FILE_NAME, __LINE__, ##__VA_ARGS__)  //自动打印换行符

#else

        #define Debug_Printf(fmt, ...)
        #define Debug_Printfln(fmt, ...)

#endif // DEBUG


#endif /* __COM_DEBUG_H__ */
