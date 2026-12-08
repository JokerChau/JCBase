#pragma once

// naming rule
// NULL_<what>/<operation>_FAILED
typedef enum JC_ArrayListStatus {
	// AL 实例状态
	JC_AL__NULL = -2,						// NULL AL实例
	JC_AL__AVAILABLE = 100,					// 可用实例
	JC_AL__INVALID_TYPE_SIZE,				// 非法数据类型（大小）
	JC_AL__ALREADY_EMPTY,					// 实例元素数量本就为0
	JC_AL__NO_CALLBACK,						// 没有回调函数
	JC_AL__NOT_CALLBACK,					// 未开启回调功能
	// 操作状态
	JC_AL__SUCCESSFUL_OP,					// 操作成功
	JC_AL__REALLOCATION_FAILED,				// 重分配内存失败
	JC_AL__REALLOC_SIZE_MAX,				// 已经到达理论最大容量，无法再涨
	JC_AL__ALLOCATION_FAILED,				// 内存分配失败
	// 参数状态
	JC_AL__CAPACITY_LESS_THAN_MIN,			// 新的最大容量小于当前元素数量
	JC_AL__COUNT_TOO_LARGE,					// 新的最大容量*类型大小
	JC_AL__NULL_RECEIVER,					// 接收器指针为 NULL
	JC_AL__INDEX_OUT_OF_BOUNDS,				// 索引超限
	JC_AL__NULL_CONTENT,					// content 参数为 NULL
} JC_ArrayListStatus;

#define JC_AL_FLAG_AUTO_SHRINK (1 << 0)
#define JC_AL_FLAG_OWN_ELEMENT (1 << 1)

/* clone 只接收一个参数，且是“原地深化”语义：
 *   容器先把源元素按字节浅拷贝到 elem 所指的缓冲区，再调用 clone；
 *   回调需要把 elem 里的指针成员换成自己分配、自己拥有的副本。
 * 返回值：0 成功；非 0 失败（失败时回调须自行回收已分配的内存）。
 * 注意：回调里拿不到源元素地址，一切信息都来自 elem 里的浅拷贝。 */
typedef int (*jcal_cloneFn)(void* elem);
typedef void (*jcal_deleteFn)(void* elem);