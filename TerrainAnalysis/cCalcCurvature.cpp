/*
 * @file    cCalcCurvature.cpp
 * @brief   曲率を算出するプログラム
 *
 * @author  荒木　光一 (Kouichi Araki)
 * @date    2026/07/01
 *
 * @copyright Copyright (c) 2026 五大開発株式会社. All rights reserved.
 * @license   This project is licensed under the MIT License.
 */
#include "cCalcCurvature.h"

// コンストラクタとデストラクタ
cCalcCurvature::cCalcCurvature(int iSizeX, int iSizeY, float fNoData, int iCalcMethod, float fDistance)
    : cCalcSlope(iSizeX, iSizeY, fNoData, iCalcMethod, fDistance)
{
    m_iSizeX = iSizeX;
    m_iSizeY = iSizeY;
    m_fNoData = fNoData;
    m_iCalcMethod = iCalcMethod;
    m_fDistance = fDistance;
}
cCalcCurvature::~cCalcCurvature()
{
}

float cCalcCurvature::CalcCurvatureMethod(float* pfPrev, float* pfCurr, float* pfNext, int j)
{
    float fCurvature;
    float fDzDx, fDzDy;

    if (static_cast<int>(cCalcCurvature::CurvatureCalcMethod::DEFAULT) == m_iCalcMethod) {

        fDzDx = (pfCurr[j+1] - 2 * pfCurr[j] + pfCurr[j-1]) / (m_fDistance * m_fDistance);
        fDzDy = (pfPrev[j] - 2 * pfCurr[j] + pfNext[j]) / (m_fDistance * m_fDistance);
        fCurvature = -100 * (fDzDx + fDzDy);
    }
    else
        fCurvature = 0.0;

    return fCurvature;
}

void cCalcCurvature::CalculateCurvature(GDALDataset* pInTif, float** ppfRetMat)
{
    FillNoData(ppfRetMat);

    // GeoTIFFのデータの3行分のバッファ
    float* pfPrev = (float*)CPLMalloc(sizeof(float) * m_iSizeX);
    float* pfCurr = (float*)CPLMalloc(sizeof(float) * m_iSizeX);
    float* pfNext = (float*)CPLMalloc(sizeof(float) * m_iSizeX);

    // 先頭2行を読み込む
    pInTif->GetRasterBand(1)->RasterIO(GF_Read, 0, 0, m_iSizeX, 1, pfPrev, m_iSizeX, 1, GDT_Float32, 0, 0);
    pInTif->GetRasterBand(1)->RasterIO(GF_Read, 0, 1, m_iSizeX, 1, pfCurr, m_iSizeX, 1, GDT_Float32, 0, 0);

    for (int i = 1; i < m_iSizeY - 1; ++i) {

        // 端はNoData
        ppfRetMat[i][0] = m_fNoData;
        ppfRetMat[i][m_iSizeX-1] = m_fNoData;

        // 次の行を読み込む
        pInTif->GetRasterBand(1)->RasterIO(GF_Read, 0, i + 1, m_iSizeX, 1, pfNext, m_iSizeX, 1, GDT_Float32, 0, 0);

        //#pragma omp parallel for
        for (int j = 1; j < m_iSizeX - 1; ++j) {
            // NoDataの場合はNoDataを設定
            if (std::fabs(pfCurr[j] - m_fNoData) <= std::numeric_limits<float>::epsilon()) {
                ppfRetMat[i][j] = m_fNoData;
            }
            else {
                // 曲率を計算
                ppfRetMat[i][j] = CalcCurvatureMethod(pfPrev, pfCurr, pfNext, j);
            }
        }

        // バッファをスライド
        float* tmp = pfPrev;
        pfPrev = pfCurr;
        pfCurr = pfNext;
        pfNext = tmp;
    }

    CPLFree(pfPrev);
    CPLFree(pfCurr);
    CPLFree(pfNext);
}
