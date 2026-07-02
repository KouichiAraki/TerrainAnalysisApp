/*
 * @file    TerrainAnalysis.cpp
 * @brief   地形解析を行うプログラム
 *
 * @author  荒木　光一 (Kouichi Araki)
 * @date    2026/07/01
 *
 * @copyright Copyright (c) 2026 五大開発株式会社. All rights reserved.
 * @license   This project is licensed under the MIT License.
 */
#include <iostream>
#include <omp.h>
#include <gdal_priv.h>
#include <cpl_conv.h>
#include "cCalcSlope.h"
#include "cCalcSmoothing.h"
#include "cCalcCurvature.h"
#ifdef _WIN32
#include <windows.h>
#include <stdlib.h>
#endif

// 地形解析の種類
enum TerrainAnalysisType
{
    SLOPE,
	SMOOTHING,
	CURVATURE,
};

//===========================================
// ワイド文字列(UTF-16) → UTF-8 変換ヘルパー
//===========================================
#ifdef _WIN32
static std::string WideToUtf8(const wchar_t* pwcStr)
{
    if (pwcStr == nullptr) return std::string();
    int iLen = WideCharToMultiByte(CP_UTF8, 0, pwcStr, -1, nullptr, 0, nullptr, nullptr);
    if (iLen <= 1) return std::string();
    std::string strResult(iLen - 1, '\0'); // 終端 NUL を除いたサイズ
    WideCharToMultiByte(CP_UTF8, 0, pwcStr, -1, &strResult[0], iLen, nullptr, nullptr);
    return strResult;
}
#endif

//===========================================
// エントリーポイント
//===========================================
#ifdef _WIN32
int wmain(int argc, wchar_t* argv[])
#else
int main(int argc, char* argv[])
#endif
{
    if (argc < 8) {
        std::cerr << "Usage: " << argv[0]
            << " <InputTiffPath> <OutputTiffPath>"
            << " <TerrainType>"
            << " <CalcMethod>"
            << " <MeshSize>"
            << " <SmoothingKernelSize <SmoothingKernelSigma>"
            << std::endl;
        std::exit(1);
    }

#ifdef _WIN32
    // argv(UTF-16) を UTF-8 に変換して保持（c_str() の寿命を保つため変数で保持）
    std::string strInputTiffPath = WideToUtf8(argv[1]);         // 入力GeoTIFFのパス(UTF-8)
    std::string strOutputTiffPath = WideToUtf8(argv[2]);        // 出力GeoTIFFのパス(UTF-8)
    const char* pcInputTiffPath = strInputTiffPath.c_str();     // 入力GeoTIFFのパス
    const char* pcOutputTiffPath = strOutputTiffPath.c_str();   // 出力GeoTIFFのパス
	int iTerrainAnalysisType = _wtoi(argv[3]);                  // 地形解析の種類
    int iCalcMethod = _wtoi(argv[4]);                           // 指定した地形解析の計算方法
    double dDistance = _wtof(argv[5]);                          // ピクセル間の距離
    float fDistance = static_cast<float>(dDistance);            // 明示的にfloatへ変換
    int iGaussianSize = _wtoi(argv[6]);                         // 平滑化で用いるガウシアンフィルタのカーネルサイズ
    double dGaussianSigma = _wtof(argv[7]);                     // 平滑化で用いるガウシアンフィルタのシグマ値
    float fGaussianSigma = static_cast<float>(dGaussianSigma);  // 明示的にfloatへ変換

#else
    char* pcInputTiffPath = argv[1];                            // 入力GeoTIFFのパス
    char* pcOutputTiffPath = argv[2];                           // 出力GeoTIFFのパス
    int iTerrainAnalysisType = std::atoi(argv[3]);              // 地形解析の種類
    int iCalcMethod = std::atoi(argv[4]);                       // 指定した地形解析の計算方法
    double dDistance = std::atof(argv[5]);                      // ピクセル間の距離
    float fDistance = static_cast<float>(dDistance);            // 明示的にfloatへ変換
    int iGaussianSize = std::atoi(argv[6]);                     // 平滑化で用いるガウシアンフィルタのカーネルサイズ
    double dGaussianSigma = std::atof(argv[7]);                 // 平滑化で用いるガウシアンフィルタのシグマ値
    float fGaussianSigma = static_cast<float>(dGaussianSigma);  // 明示的にfloatへ変換
#endif

    //===========================================
    // GDAL処理
    //===========================================
    // GDALの初期化
    GDALAllRegister();

    // GeoTIFFを開く
    GDALDataset* pInTif = (GDALDataset*)GDALOpen(pcInputTiffPath, GA_ReadOnly);
    if (pInTif == nullptr) {
        std::cerr << "Error : GDALOpen" << std::endl;
        std::exit(1);
    }

    // GeoTIFF情報の取得
    double dTransform[6];
    pInTif->GetGeoTransform(dTransform);
    int iSizeX = pInTif->GetRasterBand(1)->GetXSize();
    int iSizeY = pInTif->GetRasterBand(1)->GetYSize();
    float fNoData = (float)pInTif->GetRasterBand(1)->GetNoDataValue();
    std::cout << "1st Band Size is " << iSizeX << " x " << iSizeY << std::endl;
    std::cout << "1st No Data is " << fNoData << std::endl;

    // キャッシュ上限を設定
    GDALSetCacheMax64(sizeof(float) * iSizeX * 3);

    //===========================================
    // 計算結果を格納する配列を作成
    //===========================================
    float** ppfRetMat = (float**)CPLMalloc(sizeof(float*) * iSizeY);
    for (int i = 0; i < iSizeY; ++i)
        ppfRetMat[i] = (float*)CPLMalloc(sizeof(float) * iSizeX);

    //===========================================
    // 地形解析の計算
    //===========================================
    if (SLOPE == iTerrainAnalysisType) {
        // 傾斜量の計算
        cCalcSlope instCalcSlope = cCalcSlope(iSizeX, iSizeY, fNoData, iCalcMethod, fDistance);
        instCalcSlope.CalculateSlope(pInTif, ppfRetMat);
    }
    else if (SMOOTHING == iTerrainAnalysisType) {
        // 平滑化の計算
        cCalcSmoothing instCalcSmoothing = cCalcSmoothing(iSizeX, iSizeY, fNoData, fDistance, iGaussianSize, fGaussianSigma);
        instCalcSmoothing.CalculateSmoothing(pInTif, ppfRetMat);
    }
    else if (CURVATURE == iTerrainAnalysisType) {
        // 曲率の計算
        cCalcCurvature instCalcCurvature = cCalcCurvature(iSizeX, iSizeY, fNoData, iCalcMethod, fDistance);
        instCalcCurvature.CalculateCurvature(pInTif, ppfRetMat);
    }

    //===========================================
    // 計算結果をGeoTIFFとして出力
    //===========================================
	// 出力GeoTIFFの準備
    GDALDriver* pDriverTiff = GetGDALDriverManager()->GetDriverByName("GTiff");
    char** papszOptions = NULL;
    papszOptions = CSLSetNameValue(papszOptions, "BIGTIFF", "YES");
    papszOptions = CSLSetNameValue(papszOptions, "COMPRESS", "DEFLATE");
    papszOptions = CSLSetNameValue(papszOptions, "PREDICTOR", "2");
    papszOptions = CSLSetNameValue(papszOptions, "ZLEVEL", "9");
    //papszOptions = CSLSetNameValue(papszOptions, "COMPRESS", "LZW");

    // 出力GeoTIFFを開く
    GDALDataset* pOutTif = pDriverTiff->Create(pcOutputTiffPath, iSizeX, iSizeY, 1, GDT_Float32, papszOptions);
    if (pOutTif == nullptr) {
        std::cerr << "Error : GDALOpen" << std::endl;
        std::exit(1);
    }

	// 出力GeoTIFFに計算結果を書き込む
    pOutTif->GetRasterBand(1)->SetNoDataValue((double)fNoData);
    pOutTif->SetGeoTransform(dTransform);
    pOutTif->SetProjection(pInTif->GetProjectionRef());
    for (int i = 0; i < iSizeY; ++i)
        CPLErr Ret = pOutTif->GetRasterBand(1)->RasterIO(GF_Write, 0, i, iSizeX, 1, ppfRetMat[i], iSizeX, 1, GDT_Float32, 0, 0);

    // メモリ解放
    for (int i = 0; i < iSizeY; ++i)
        CPLFree(ppfRetMat[i]);
    CPLFree(ppfRetMat);
    GDALClose(pInTif);
    GDALClose(pOutTif);

    return 0;
}
