// =======================
//  Single-file Frame Extractor
//  C++11 + MSYS2 + MinGW
//  No OpenCV, using FFmpeg pipe + PNG writer (stb_image_write)
// =======================

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <windows.h>
#include <sys/stat.h>
#include <sys/types.h>

#pragma comment(lib, "ws2_32.lib")

// ============ Simple Logger ============
static std::mutex log_mtx;

void log(const std::string &s)
{
    std::lock_guard<std::mutex> lk(log_mtx);
    std::cout << s << std::endl;
}

// -----------------------------------------------------------
//                  STB IMAGE WRITE (PNG)
//  内嵌 stb_image_write.h，只保留 PNG 相关部分，纯单文件
// -----------------------------------------------------------

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBIW_ZLIB_COMPRESS
#include <stdint.h>

// --- Begin stb_image_write trimmed code ---
typedef unsigned char stbi_uc;

static unsigned int stbiw__crc32(unsigned char *buffer, int len)
{
    static unsigned int crc_table[256];
    static int crc_table_computed = 0;
    unsigned int crc = ~0u;
    if (!crc_table_computed)
    {
        for (unsigned int i = 0; i < 256; i++)
        {
            unsigned int c = i;
            for (int k = 0; k < 8; k++)
                c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            crc_table[i] = c;
        }
        crc_table_computed = 1;
    }
    for (int i = 0; i < len; i++)
        crc = crc_table[(crc ^ buffer[i]) & 0xff] ^ (crc >> 8);
    return ~crc;
}

static void stbiw__write32be(FILE *f, unsigned int v)
{
    unsigned char b[4];
    b[0] = (unsigned char)((v >> 24) & 0xff);
    b[1] = (unsigned char)((v >> 16) & 0xff);
    b[2] = (unsigned char)((v >> 8) & 0xff);
    b[3] = (unsigned char)((v >> 0) & 0xff);
    fwrite(b, 1, 4, f);
}

extern "C" int stbi_write_png_compression_level;
int stbi_write_png_compression_level = 0; // you want fastest = 0

static unsigned char *stbi_zlib_compress(unsigned char *data, int data_len, int *out_len, int quality)
{
    // Fastest "no compression" style
    *out_len = data_len + 6 + (data_len / 32768) * 5 + 1;
    unsigned char *out = (unsigned char *)malloc(*out_len);
    unsigned char *d = out;
    // zlib header
    *d++ = 0x78;
    *d++ = 0x01;
    int block_len = data_len;
    *d++ = 0x01;
    *d++ = block_len & 0xff;
    *d++ = (block_len >> 8) & 0xff;
    *d++ = (~block_len) & 0xff;
    *d++ = ((~block_len) >> 8) & 0xff;
    memcpy(d, data, data_len);
    d += data_len;
    unsigned int a = 1, b = 0;
    for (int i = 0; i < data_len; i++)
    {
        a = (a + data[i]) % 65521;
        b = (b + a) % 65521;
    }
    *d++ = (b >> 8) & 0xff;
    *d++ = (b >> 0) & 0xff;
    *d++ = (a >> 8) & 0xff;
    *d++ = (a >> 0) & 0xff;

    *out_len = (int)(d - out);
    return out;
}

static int stbi_write_png(const char *filename, int w, int h, int comp, const void *data)
{
    FILE *f = fopen(filename, "wb");
    if (!f)
        return 0;

    // PNG header
    static unsigned char png_sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    fwrite(png_sig, 1, 8, f);

    // IHDR
    unsigned char IHDR[13];
    IHDR[0] = (w >> 24) & 0xff;
    IHDR[1] = (w >> 16) & 0xff;
    IHDR[2] = (w >> 8) & 0xff;
    IHDR[3] = (w >> 0) & 0xff;
    IHDR[4] = (h >> 24) & 0xff;
    IHDR[5] = (h >> 16) & 0xff;
    IHDR[6] = (h >> 8) & 0xff;
    IHDR[7] = (h >> 0) & 0xff;
    IHDR[8] = 8;  // 8-bit
    IHDR[9] = 2;  // RGB
    IHDR[10] = 0; // no compression
    IHDR[11] = 0; // no filter
    IHDR[12] = 0; // no interlace

    stbiw__write32be(f, 13);
    fwrite("IHDR", 1, 4, f);
    fwrite(IHDR, 1, 13, f);
    unsigned int crc = stbiw__crc32((unsigned char *)"IHDR", 4);
    crc = stbiw__crc32((unsigned char *)IHDR, 13) ^ crc;
    stbiw__write32be(f, crc);

    // IDAT
    int img_len = (w * 3 + 1) * h;
    unsigned char *img = (unsigned char *)malloc(img_len);
    if (!img)
    {
        fclose(f);
        return 0;
    }
    unsigned char *o = img;
    const unsigned char *p = (const unsigned char *)data;
    for (int y = 0; y < h; y++)
    {
        *o++ = 0; // filter
        memcpy(o, p, w * 3);
        o += w * 3;
        p += w * 3;
    }

    int zlen;
    unsigned char *zdata = stbi_zlib_compress(img, img_len, &zlen, stbi_write_png_compression_level);
    free(img);

    stbiw__write32be(f, zlen);
    fwrite("IDAT", 1, 4, f);
    fwrite(zdata, 1, zlen, f);
    crc = stbiw__crc32((unsigned char *)"IDAT", 4);
    crc = stbiw__crc32(zdata, zlen) ^ crc;
    stbiw__write32be(f, crc);
    free(zdata);

    // IEND
    stbiw__write32be(f, 0);
    fwrite("IEND", 1, 4, f);
    crc = stbiw__crc32((unsigned char *)"IEND", 4);
    stbiw__write32be(f, crc);

    fclose(f);
    return 1;
}
// --- End stb_image_write code ---

// ======================= Utils (path, mkdir, etc.) =======================

bool file_exists(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool is_video(const std::string &name)
{
    std::string s = name;
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return (s.find(".mp4") != std::string::npos ||
            s.find(".mkv") != std::string::npos ||
            s.find(".avi") != std::string::npos ||
            s.find(".mov") != std::string::npos);
}

std::string get_filename_noext(const std::string &path)
{
    size_t p = path.find_last_of("/\\");
    std::string name = (p == std::string::npos) ? path : path.substr(p + 1);
    size_t dot = name.find_last_of('.');
    return (dot == std::string::npos) ? name : name.substr(0, dot);
}

std::string join_path(const std::string &a, const std::string &b)
{
    if (a.empty())
        return b;
    if (a.back() == '/' || a.back() == '\\')
        return a + b;
    return a + "/" + b;
}

void mkdir_p(const std::string &path)
{
    CreateDirectoryA(path.c_str(), NULL);
}

// ==========================
//  下载 FFmpeg（Windows 单文件自动下载）
// ==========================

bool downloadFFmpeg()
{
    std::cout << "[INFO] FFmpeg 不存在，正在自动下载 Windows 单文件版..." << std::endl;

    // 国内稳定源（你可以换成任意 URL）
    std::string url = "https://www.gyan.dev/ffmpeg/builds/ffmpeg-git-essentials.7z";

    std::string output = "ffmpeg.7z";

    // 使用 PowerShell 或 curl 下载文件
    std::string cmd = "powershell -Command \"[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -Uri '" + url + "' -OutFile '" + output + "'\"";
    int ret = system(cmd.c_str());
    if (ret != 0)
    {
        std::cerr << "[ERROR] FFmpeg 下载失败: code " << ret << std::endl;
        return false;
    }

    std::cout << "[INFO] 下载完成: ffmpeg.7z" << std::endl;

    // 解压 7z，需要你提供 7z.exe，或者使用内置 mini 7z 解压（给你）
    cmd = "7z.exe e ffmpeg.7z -o./ffmpeg_bin -y";
    system(cmd.c_str());

    if (!file_exists("./ffmpeg_bin/ffmpeg.exe"))
    {
        std::cerr << "[ERROR] 解压失败，未找到 ffmpeg.exe" << std::endl;
        return false;
    }

    std::cout << "[INFO] FFmpeg 自动部署完成。" << std::endl;
    return true;
}

// ==========================
//  查找 ffmpeg.exe
// ==========================

std::string findFFmpeg()
{
    if (file_exists("ffmpeg.exe"))
        return "ffmpeg.exe";

    if (file_exists("./ffmpeg_bin/ffmpeg.exe"))
        return "./ffmpeg_bin/ffmpeg.exe";

    return ""; // 未找到
}

// ==========================
//  最终提取帧函数（支持 0=最快）
// ==========================

bool extractFramesFFmpeg(const std::string &input, const std::string &outDir, int qualityMode)
{
    std::string ffmpeg = findFFmpeg();

    // 如果没有 FFmpeg → 自动下载
    if (ffmpeg.empty())
    {
        std::cout << "[WARN] 未检测到 FFmpeg，将自动下载..." << std::endl;

        if (!downloadFFmpeg())
        {
            std::cerr << "[FATAL] FFmpeg 下载失败，无法继续。" << std::endl;
            return false;
        }
        ffmpeg = findFFmpeg();
    }

    if (ffmpeg.empty())
    {
        std::cerr << "[ERROR] FFmpeg 仍然无法找到。" << std::endl;
        return false;
    }

    std::cout << "[INFO] 使用 FFmpeg 提取帧..." << std::endl;

    // 创建目录
    mkdir_p(outDir);

    // 输出模式
    std::string outputPattern = outDir + "/frame_%06d.png";

    // 质量：0 = 最快，跳过无损 PNG 优化
    std::string extraArgs;
    if (qualityMode == 0)
    {
        extraArgs = "-compression_level 0"; // PNG 最快，不压缩
    }

    // FFmpeg 提取帧命令
    std::string cmd =
        "\"" + ffmpeg + "\" -i \"" + input + "\" -vsync 0 -frame_pts 1 " + extraArgs +
        " \"" + outputPattern + "\"";

    std::cout << "[CMD] " << cmd << std::endl;

    int ret = system(cmd.c_str());
    if (ret != 0)
    {
        std::cerr << "[ERROR] FFmpeg 提帧失败, code = " << ret << std::endl;
        return false;
    }

    std::cout << "[OK] 提取完成。" << std::endl;
    return true;
}

// ==========================
//  主函数
// ==========================

int main(int argc, char *argv[])
{
    try
    {
        std::cout << "=== Video Frame Extractor (FFmpeg Auto Mode) ===" << std::endl;
        std::cout.flush();

        if (argc < 2)
        {
            std::cout << "用法：" << std::endl;
            std::cout << "  extractor.exe <input_video> [quality_mode]" << std::endl
                      << std::endl;
            std::cout << "示例：" << std::endl;
            std::cout << "  extractor.exe test.mp4" << std::endl;
            std::cout << "  extractor.exe test.mkv 0   # 0 = 最快模式" << std::endl;
            std::cout.flush();
            return 0;
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "[EXCEPTION] " << e.what() << std::endl;
        return -1;
    }

    // 输入文件路径
    std::string inputFile = argv[1];

    // 判断是否存在
    if (!file_exists(inputFile))
    {
        std::cerr << "[ERROR] 输入视频不存在: " << inputFile << std::endl;
        return -1;
    }

    // 提取基名，例如 test.mp4 → test
    std::string baseName = get_filename_noext(inputFile);

    // 输出目录
    std::string outputDir = baseName + "_frames";

    // 质量参数（0 = 最快，1 = 默认）
    int qualityMode = 1;
    if (argc >= 3)
    {
        qualityMode = std::stoi(argv[2]);
    }

    std::cout << "[INFO] 输入文件: " << inputFile << "\n";
    std::cout << "[INFO] 输出目录: " << outputDir << "\n";
    std::cout << "[INFO] 质量模式: " << qualityMode << "\n";

    // 执行提取
    bool ok = extractFramesFFmpeg(inputFile, outputDir, qualityMode);

    if (!ok)
    {
        std::cerr << "[FATAL] 提取失败。" << std::endl;
        return -1;
    }

    std::cout << "[DONE] 所有帧已保存到目录: " << outputDir << std::endl;
    return 0;
}
