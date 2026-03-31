# 设计文档: MAPI SDK for C++

## 总览

本设计文档描述了一个专注于邮件附件下载的 C++ MAPI (Messaging Application Programming Interface) 协议库实现。该库实现 MAPI 协议的核心子集，专门用于从 Exchange 服务器下载指定邮件的附件。实现遵循标准的 MAPI 协议流程：Connect → Logon → GetPropertiesSpecific → OpenMessage → GetAttachmentTable，提供简洁、高效的 API 接口。

## 认证方式

使用增强型NTML认证（NTLM EAP）来进行接口认证。以下是基于libcurl的简单示例：

```cpp
CURL *curl = curl_easy_init();

curl_easy_setopt(curl, CURLOPT_HTTPAUTH, CURLAUTH_NEGOTIATE);
curl_easy_setopt(curl, CURLOPT_USERPWD, "YOURDOMAIN\\youruser:password");

curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPPER, 1L);
curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

```

## 请求头

1. Content-Type：固定是application/mapi-http
2. X-ClientInfo：格式为全局唯一的guid+冒号+自增整数，例如（{2EF33C39-49C8-421C-B876-CDF7F2AC3AA0}:123）。客户端的所有请求使用的guid必须一样
3. X-RequestId：格式为全局唯一的guid+冒号+自增整数，例如（{2EF33C39-49C8-421C-B876-CDF7F2AC3AA0}:123）。客户端的同一个会话下的所有请求使用的guid必须一样
4. X-ClientApplication：该参数作为参数由调用方传入
5. X-RequestType：该参数作为参数由调用方传入

## 公共响应结果解析

1. 所有请求的响应结果都含有公共部分
2. 公共部分由多行字符串组成，每行以二进制`0x0D0A`结尾
3. 空行表示公共部分的结束
4. 这一部分先简单保存到响应结果的`commonResponse`字段中

## Connect接口

接口入参为`UserDN`，其类型是`ASCII string`，无需null字符结尾

请求body体是一个紧凑排列的二进制buffer，其结构如下：

1. UserDN
2. Flag(4 bytes)：使用固定值0x00000000
3. DefaultCodePage(4 bytes)：使用固定值0x0003A800，小端序
4. LcidSort(4 bytes)：使用固定值0x00080400，小端序
5. LciString(4 bytes)：使用固定值0x00080400，小端序
6. AuxiliaryBufferSize(4 bytes)：使用固定值0x00000000
7. AuxiliaryBuffer(1 byte)：使用固定值0x00

响应body体也是一个紧凑排列的二进制buffer，其结构如下：

1. StatusCode(4 bytes)：小端序表示的一个无符号整型数
2. ErrorCode(4 bytes)：小端序表示的一个无符号整型数
3. PollsMax(4 bytes)：小端序表示的一个无符号整型数
4. RetryCount(4 bytes)：小端序表示的一个无符号整型数
5. RetryDelay(4 bytes)：小端序表示的一个无符号整型数
6. DnPrefix：类型是`null-terminated ASCII string`
7. DisplayName：类型是`null-terminated Unicode string`

Connect请求成功之后还需要从请求结果的响应头中获取服务器返回的Cookie，用于后续所有请求

## Execute类型请求

### 请求体构成

Execute类型的请求体是一个紧凑排列的二进制buffer，其结构如下：

1. Flags(4 bytes)：使用固定值0x03000000，表示不对响应结果进行压缩和异或处理
2. RopBufferSize(4 bytes)：小端序表示的一个无符号整数，标识请求RopBuffer的大小
3. RopBuffer：类型为字节数组
4. MaxRopOut(4 bytes)：小端序表示的一个无符号整数，标识请求成功响应结果的最大大小，使用固定值0x07800000
5. AuxiliaryBufferSize(4 bytes)：使用固定值0x00000000
6. AuxiliaryBuffer(1 byte)：使用固定值0x00

根据上述结构，需要一个公共方法，其入参为`ropBuffer`，用于构造Execute类型的请求体

### RopBuffer构成

RopBuffer是一个紧凑排列的二进制buffer，其结构如下：

1. RPCHEADEREXT：提供Payload相关的元信息
2. Payload：不同的Rop请求的请求体，类型为字节数组

根据上述结构，需要一个公共方法，其入参为`rpcHeaderExt`和`payload`，用于构造RopBuffer

### RCPHEADEREXT

RCPHEADEREXT是一个紧凑排列的二进制buffer，其结构如下：

1. Version(2 bytes)：使用固定值0x0000
2. Flags(2 bytes)：使用固定值0x0400，标识这是最后最后一个头信息，且Payload没有被压缩也没有被编码
3. Size(2 bytes)：小端序表示的一个无符号整数，标识Payload的长度
4. SizeActual(2 bytes)：因为我们这里没有对Payload进行压缩，所以与Size相等

### Payload

Payload是一个紧凑排列的二进制buffer，其结构如下：

1. RopSize(2 bytes)：小端序表示的一个无符号整数，包含标识RopSize+RopsList的长度
2. RopsList：类型为字节数组
3. ServerObjectHandleTable：用于表示被RopBuffer引用的Server object handle。类型是一个数组，元素是长度为4字节的无符号整型数，小端序。RopsList之后剩余部分均为ServerObjectHanldeTable的元素

根据上述结构，需要一个公共方法，其入参为`ropsList`和`serverObjectHandle`，用于构造Payload

### 响应体公共部分结构

Execute类型的请求体是一个紧凑排列的二进制buffer，其结构如下：

1. MetaTags和AdditionalHeaders：这两部分以`0x0D0A`分割成多行，当遇到一个空行时标识结束。其中AdditionalHeaders通常以`X-`开头
2. StatusCode(4 bytes)：小端序表示的无符号整数
3. ErrorCode(4 bytes)：小端序表示的无符号整数
4. Flags(4 bytes)：固定值0x00000000
5. RopBufferSize(4 bytes)：小端序表示的无符号整数，标识RopBuffer的长度
6. RopBuffer：类型为二进制数组，长度由RopBufferSize标识
7. AuxiliaryBufferSize(4 bytes)：暂时忽略此字段的解析
8. AuxiliaryBuffer：暂时忽略这个Buffer的解析

根据上述结构，需要一个公共方法，用于解析Execute类型请求的公共部分

### 响应体中RopBuffer及其内部的RPCHEADREEXT、Payload的结构

这一部分与请求体的RopBuffer、RPCHEADREEXT、Payload一致

### Logon请求

Logon RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：小端序表示的无符号整数，使用固定值0xFE
2. LogonId(1 byte)：小端序表示的无符号整数
3. OutputHandleIndex(1 byte)：小端序表述的无符号整数，标识输出的Server object在Server object handle table中的存储位置
4. LogonFlags(1 byte)：使用固定值0x01，标识登录私密邮箱
5. OpenFlags(4 bytes)：使用固定值0x0C040021
6. StoreState(4 bytes)：使用固定值0x00000000
7. EssdnSize(2 bytes)：标识Essdn的长度
8. Essdn：类型是`null-terminated ASCII string`，标识当前登录的邮箱

根据上述结构，需要一个方法，其入参为`essdn`、`logonId`和`outputHandleIndex`，用于构造LogonRopList

### Logon请求响应RopsList结构

1. RopId(1 byte)：类型为无符号整型数，标识Rop请求的类型
2. OutputHandleIndex(1 byte)：类型为无符号整型数，标识请求输出的Server object句柄在Server object handle table的索引位置
3. ReturnValue(4 byte)：固定为0x00000000
4. LogonFlags(1 byte)：标识logon的类型
5. FolderIds(104 bytes)：这部分跳过，不解析
6. ResponseFlags(1 byte)：标识邮箱的状态
7. MailboxGuid(16 bytes)：邮箱的唯一标识id
8. ReplId(2 bytes)：本次登录的replica ID
9. ReplGuid(16 bytes)：replica ID对应的GUID
10. LogonTime(8 bytes)：忽略不解析
11. GwartTime(8 bytes)：忽略不解析
12. StoreState(4 bytes)：忽略不解析

### GetPropertiesSpecific请求

GetProperteisSpecific RopList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：类型为无符号整型数，固定值0x07
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. IputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. PropertySizeLimit(2 bytes)：固定值0x0000
5. WantUnicode(2 bytes)：固定值0x0000
6. PropertyTagCount(2 bytes)：小端序表示的无符号整型数，标识查询的属性个数
7. ProptertyTags：标识待获取的属性，类型是一个数组，元素数量有PropertyTagCount决定，每个元素的类型为PropertyTag

PropertyTag的结构如下：

1. PropertyType(2 bytes)：小端序表示的无符号整型数，用于标识属性类型
2. PropertyeId(2 bytes)：小端序表示的无符号整型数，用于标识属性id

PropertyType枚举：

1. PtypInteger16: 0x0002
2. PtypInteger32: 0x0003
3. PtypFloating32: 0x0004
4. PtypFloating64: 0x0005
5. PtypCurrency: 0x0006
6. PtypFloatingTime: 0x0007
7. PtypErrorCode: 0x000A
8. PtypBoolean: 0x000B
9. PtypInteger64: 0x0014
10. PtypString: 0x001F
11. PtypString8: 0x001E
12. PtypTime: 0x0040
13. PtypGuid: 0x0048
14. PtypServerId: 0x00FB
15. PtypRestriction: 0x00FD
16. PtypRuleAction: 0x00FE
17. PtypBinary: 0x0102
18. PtypMultipleInteger16: 0x1002
19. PtypMultipleInteger32: 0x1003
20. PtypMultipleFolating32: 0x1004
21. PtypMultipleFloating64: 0x1005
22. PtypMultipleFloatingTime: 0x1007
23. PtypMultipleInteger64: 0x1014
24. PtypMultipleString: 0x101F
25. PytpMultipleString8: 0x101E
26. PtypMultipleTime: 0x1040
27. PtypMultipleBinary: 0x1102
28. PtypUnspecified: 0x0000
29. PtypNull: 0x0001
30. PtypObject: 0x000D

### GetPropertiesSpecific请求响应RopsList结构

1. RopId(1 byte)：无符号整型数，固定为0x07
2. InputHandleIndex(1 byte)：无符号整型数，与请求的InputHandleIndex一致
3. ReturnValue(4 bytes)：固定为0x00000000
4. RowData：获取的属性内容

### OpenMessage请求

OpenMessage RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：无符号整型数，固定为0x03
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
5. CodePageId(2 bytes)：固定为0xFF0F
6. FolderId(8 bytes)：标识需要打开的Message所在的文件还
7. OpenModeFlags(1 byte)：固定为0x00
8. MessageId(8 bytes)：标识需要打开的Message

### OpenMessage请求响应RopsList结构

1. RopId(1 byte)：无符号整型数，固定为0x03
2. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
3. ReturnValue(4 bytes)：固定值0x00000000
4. HasNamedProperties(1 byte)：类型为布尔值，标识Message是否带有命名的属性
5. SubjectPrefix：类型为TypedString，标识标题的前缀
6. NormalizedSubject：类型为TypedString，标识标准化的标题
7. RecipientCount(2 bytes)：小端序表示的无符号整型数，表示收件人数量
8. ColumnCount(2 bytes)：忽略不解析
9. RecipientColumns：忽略不解析
10. RowCount(1 bytes)：忽略不解析
11. RecipientRows：忽略不解析

### GetAttachmentTable请求

GetAttachmentTable RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：固定值0x21
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
5. TableFlags：使用Standard，固定值0x00

### GetAttachmentTable请求响应RopsList结构

1. RopId(1 byte)：固定值0x21
2. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
3. ReturnValue(4 byte)：小端序表示的无符号整型数，标识ROP的状态

### SetColumns请求

SetColunms RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：固定值0x12
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. SetColumnsFlags(1 byte)：使用固定值0x00
5. PropertyTagCount(2 bytes)：小端序表示的无符号整数，表示PropertyTags的数量
6. PropertyTags：一个数组，数组元素的类型为PropertyTag

### SetColumns请求响应RopsList结构

1. RopId(1 byte)：固定值0x12
2. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
3. ReturnValue(4 byte)：小端序表示的无符号整型数，标识ROP的状态
4. TableStatus：枚举类型TableStatus

TableStatus枚举：

1. TBLSTAT_COMPLETE: 0x00
2. TBLSTAT_SORTING: 0x09
3. TBLSTAT_SORT_ERROR: 0x0A
4. TBLSTAT_SETTING_COLS: 0x0B
5. TBLSTAT_SETCOL_ERROR: 0x0D
6. TBLSTAT_RESTRICTING: 0x0E
7. TBLSTAT_RESTRICT_ERROR: 0x0F

### QueryRows请求

QueryRows RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：固定值0x15
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. QueryRowsFlags(1 byte)：这里使用固定值0x00
5. ForwardRead(1 byte)：这里使用固定值0x01
6. RowCount(2 byte)：这里使用固定值0xFFFF

### QueryRows请求响应RopsList结构

1. RopId(1 byte)：固定值0x15
2. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
3. ReturnValue(4 byte)：小端序表示的无符号整型数，标识ROP的状态
4. Origin(1 byte)：枚举类型Bookmark
5. RowCount(2 bytes)：小端序表示的无符号整数，标识RowData中属性结构的数量
6. RowData：一个列表，元素的类型为PropertyRow，直接用二进制数组存储

### OpenAttachment请求

OpenAttachment RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：无符号整型数，固定为0x22
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
5. OpenAttachmentFlags(1 byte)：固定值0x01
6. AttachmentID(4 bytes)：小端序表示的无符号整数，标识需要打开的附件

### OpenAttachment请求响应RopsList结构

1. RopId(1 byte)：固定值0x22
2. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
3. ReturnValue(4 byte)：小端序表示的无符号整型数，标识ROP的状态

### OpenStream请求

OpenStream RopsList是一个紧凑排列的二进制buffer，其结构如下：

1. RopId(1 byte)：无符号整型数，固定为0x2B
2. LogonId(1 byte)：类型为无符号整型数，标识关联的登录会话
3. InputHandleIndex(1 byte)：类型为无符号整型数，标识引用的句柄在Server object handle table中的索引位置
4. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
5. PropertyTag(4 bytes)：类型为ProperTyTag，标识读取对象的属性字段
6. OpenModeFlags(1 byte)：使用固定值0x00

### OpenStream请求响应RopsList结构

1. RopId(1 byte)：固定值0x2B
2. OutputHandleIndex(1 byte)：类型为无符号整型数，标识输出的句柄在Server object handle table中的索引位置
3. ReturnValue(4 byte)：小端序表示的无符号整型数，标识ROP的状态
4. StreamSize(4 bytes)：小端序表示的无符号整数，标识流的大小