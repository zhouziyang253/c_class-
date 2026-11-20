# else-if 

# switch
switch (表达式){
    case 情况一 : 执行语句一 ;
    case 情况二 : 执行语句二;
    ...
    default: ;
}
1. 选择一个case执行，如果都没有，则执行default的语句；
2. default不是必需的； 
3. default的位置不一定要在最后面，也可以把放在中间；
4. case 可以叠起来，比方说：
```c
swithch(c){
    case'1':case'2':case'3':
    case'4':case'5':case'6':
        ndight['c'-'0']++;
        break;
}
```
这里有一个break，是为了防止重复执行情况。

# while / for

# 逗号表达式
从左往右来看，例如for循环的初始条件需要初始化两个值，就可以在第一个分号之前加上逗号表示。

# do -while
先做一次然后再决定是否循环

# goto
可以使用goto跑到某一个地方4

# 函数
- 被调用函数使用return返回值
- 如果返回值与申明的返回的数据类型不一样，那么就会返回申明的数据类型，做强制类型转化。
- 调用函数可以忽略返回值。且return也不一定需要写上表达式。当return后面没有表达式时，函数将不会返回值。
- void函数不需要返回值，其他类型的函数还是加上返回值。
