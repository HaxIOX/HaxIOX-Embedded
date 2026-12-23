#include "dji_model.h"

// --- DJI Model Identification based on Serial Number ---
typedef struct
{
    const char *prefix;
    const char *model_name;
} dji_prefix_to_model_t;

// 此映射表根据您提供的Python脚本转换而来
// This mapping is derived from the provided Python script.
const dji_prefix_to_model_t dji_prefix_map[] = {
    {"1Z", "Matrice 300 RTK"},
    {"3H", "Matrice 300 RTK"},
    {"M6", "Matrice 600 系列"},
    {"M8", "Matrice 600 系列"},
    {"05", "AGRAS MG-1 系列"},
    {"08", "AGRAS MG-1 系列"},
    {"0C", "AGRAS MG-1 系列"},
    {"0D", "AGRAS MG-1 系列"},
    {"0Y", "AGRAS MG-1 系列"},
    {"DA", "AGRAS MG-1 系列"},
    {"DI", "AGRAS MG-1 系列"},
    {"12", "AGRAS MG-1 系列"},
    {"14", "AGRAS MG-1 系列"},
    {"17", "AGRAS MG-1 系列"},
    {"45", "AGRAS T10"},
    {"3T", "AGRAS T10"},
    {"3U", "AGRAS T10"},
    {"4V", "AGRAS T10"},
    {"15", "Avata"}, // 注意: "15" 被多个型号共用，将以第一个匹配为准
    {"37", "FPV／Goggles"},
    {"0D", "FPV／Goggles"},
    {"0F", "FPV／Goggles"},
    {"FH", "Inspire 1 系列"},
    {"W1", "Inspire 1 系列"},
    {"W2", "Inspire 1 系列"},
    {"03", "Inspire 1 系列"},
    {"04", "Inspire 1 系列"},
    {"EB", "Inspire 2"},
    {"EH", "Inspire 2"},
    {"FA", "Inspire 2"},
    {"FB", "Inspire 2"},
    {"FC", "Inspire 2"},
    {"HI", "Inspire 2"},
    {"IA", "Inspire 2"},
    {"09", "Inspire 2"},
    {"0A", "Inspire 2"},
    {"0D", "Inspire 2"},
    {"15", "Inspire 3"},
    {"DK", "Matrice 100"},
    {"ED", "Matrice 100"},
    {"EK", "Matrice 100"},
    {"FJ", "Matrice 100"},
    {"M0", "Matrice 100"},
    {"P0", "Matrice 100"},
    {"04", "Matrice 100"},
    {"1D", "Matrice 200/210 系列"},
    {"1G", "Matrice 200/210 系列"},
    {"FI", "Matrice 200/210 系列"},
    {"GF", "Matrice 200/210 系列"},
    {"09", "Matrice 200/210 系列"},
    {"0F", "Matrice 200/210 系列"},
    {"0G", "Matrice 200/210 系列"},
    {"0N", "Matrice 200/210 系列"},
    {"17", "Matrice 200/210 系列"},
    {"15", "Matrice 30"},
    {"0K", "Mavic 2 系列"},
    {"0M", "Mavic 2 系列"},
    {"0P", "Mavic 2 系列"},
    {"12", "Mavic 2 系列"},
    {"13", "Mavic 2 系列"},
    {"16", "Mavic 2 系列"},
    {"1A", "Mavic 2 系列"},
    {"27", "Mavic 2 系列"},
    {"29", "Mavic 2 系列"},
    {"4G", "Mavic 2 系列"},
    {"FJ", "Mavic 2 系列"},
    {"FK", "Mavic 2 系列"},
    {"GD", "Mavic 2 系列"},
    {"IA", "Mavic 2 系列"},
    {"ID", "Mavic 2 系列"},
    {"SM", "Mavic 2 系列"},
    {"YC", "Mavic 2 系列"},
    {"15", "Mavic 3/3 Cine/3E/3T"},
    {"45", "Mavic 3/3 Cine/3E/3T"},
    {"4E", "Mavic 3/3 Cine/3E/3T"},
    {"56", "Mavic 3/3 Cine/3E/3T"},
    {"0K", "Mavic Air 系列"},
    {"15", "Mavic Air 系列"},
    {"1W", "Mavic Air 系列"},
    {"3N", "Mavic Air 系列"},
    {"3Y", "Mavic Air 系列"},
    {"1S", "Mavic Mini/ Mini 2 系列"},
    {"1T", "Mavic Mini/ Mini 2 系列"},
    {"1U", "Mavic Mini/ Mini 2 系列"},
    {"1W", "Mavic Mini/ Mini 2 系列"},
    {"37", "Mavic Mini/ Mini 2 系列"},
    {"39", "Mavic Mini/ Mini 2 系列"},
    {"48", "Mavic Mini/ Mini 2 系列"},
    {"3N", "Mavic Mini/ Mini 2 系列"},
    {"3Q", "Mavic Mini/ Mini 2 系列"},
    {"5D", "Mavic Mini/ Mini 2 系列"},
    {"5F", "Mavic Mini/ Mini 2 系列"},
    {"HH", "Mavic Mini/ Mini 2 系列"},
    {"HI", "Mavic Mini/ Mini 2 系列"},
    {"HK", "Mavic Mini/ Mini 2 系列"},
    {"JF", "Mavic Mini/ Mini 2 系列"},
    {"JH", "Mavic Mini/ Mini 2 系列"},
    {"YC", "Mavic Mini/ Mini 2 系列"},
    {"08", "Mavic Pro/Pro Platinum"},
    {"09", "Mavic Pro/Pro Platinum"},
    {"1S", "Mini SE"},
    {"1T", "Mini SE"},
    {"3Q", "Mini SE"},
    {"3T", "Mini SE"},
    {"4A", "Mini SE"},
    {"4C", "Mini SE"},
    {"4D", "Mini SE"},
    {"4G", "Mini SE"},
    {"YC", "Mini SE"},
    {"6C", "Mini 2 SE"},
    {"07", "Phantom 2"},
    {"0J", "Phantom 3 全系列"},
    {"GA", "Phantom 3 全系列"},
    {"GB", "Phantom 3 全系列"},
    {"HG", "Phantom 3 全系列"},
    {"P5", "Phantom 3 全系列"},
    {"P7", "Phantom 3 全系列"},
    {"03", "Phantom 3 全系列"},
    {"06", "Phantom 3 全系列"},
    {"07", "Phantom 3 全系列"},
    {"08", "Phantom 3 全系列"},
    {"0U", "Phantom 4 全系列"},
    {"0V", "Phantom 4 全系列"},
    {"0Y", "Phantom 4 全系列"},
    {"0Z", "Phantom 4 全系列"},
    {"11", "Phantom 4 全系列"},
    {"18", "Phantom 4 全系列"},
    {"1U", "Phantom 4 全系列"},
    {"37", "Phantom 4 全系列"},
    {"04", "Phantom 4 全系列"},
    {"07", "Phantom 4 全系列"},
    {"08", "Phantom 4 全系列"},
    {"0A", "Phantom 4 全系列"},
    {"0B", "Phantom 4 全系列"},
    {"0D", "Phantom 4 全系列"},
    {"0H", "Phantom 4 全系列"},
    {"0A", "Spark"},
    {"0B", "Spark"},
    {"0C", "Spark"},
    {"0T", "Tello"},
    {"0Q", "Wind 系列"},
    {"20", "Wind 系列"},
    {"06", "Wind 系列"},
    {"895", "DJI Air 3S"},
};

/**
 * @brief 根据序列号识别大疆无人机型号
 * * @param sn_in 输入的原始序列号 (UAS ID)
 * @return const char* 返回识别出的机型系列名称，如果无法识别则返回 "未知机型"
 */
const char *identify_dji_model(const char *sn_in)
{
    if (sn_in == NULL || strlen(sn_in) == 0)
    {
        return "未知机型";
    }

    // 创建一个可修改的、大写的序列号副本以进行处理
    // UAS ID 最长为20个字符，但为 "1581F" 等前缀留出更多缓冲区
    char sn_work[40] = {0};
    strncpy(sn_work, sn_in, sizeof(sn_work) - 1);

    // 转换为大写
    for (int i = 0; sn_work[i]; i++)
    {
        sn_work[i] = toupper((unsigned char)sn_work[i]);
    }

    char *core = sn_work;

    // 1. 处理 "1581F" Remote ID 前缀
    if (strncmp(core, "1581F", 5) == 0)
    {
        core = core + 5;
        // 如果存在，移除结尾的 '0'
        int core_len = strlen(core);
        if (core_len > 0 && core[core_len - 1] == '0')
        {
            core[core_len - 1] = '\0'; // 临时将字符串在 '0' 之前结束
        }
    }

    // 2. 遍历映射表，查找匹配的前缀
    int map_size = sizeof(dji_prefix_map) / sizeof(dji_prefix_to_model_t);
    for (int i = 0; i < map_size; i++)
    {
        const char *pfx = dji_prefix_map[i].prefix;
        if (strncmp(core, pfx, strlen(pfx)) == 0)
        {
            return dji_prefix_map[i].model_name; // 找到匹配项
        }
    }

    // 3. 如果没有找到匹配项
    return "未知机型";
}
// --- End of DJI Model Identification ---
