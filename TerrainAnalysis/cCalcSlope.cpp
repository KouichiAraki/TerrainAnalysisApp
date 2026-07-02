/*
 * @file    cCalcSlope.cpp
 * @brief   傾斜量を算出するプログラム
 *
 * @author  荒木　光一 (Kouichi Araki)
 * @date    2026/07/01
 *
 * @copyright Copyright (c) 2026 五大開発株式会社. All rights reserved.
 * @license   This project is licensed under the MIT License.
 */
#include "cCalcSlope.h"

// コンストラクタとデストラクタ
cCalcSlope::cCalcSlope(int iSizeX, int iSizeY, float fNoData, int iCalcMethod, float fDistance)
{
	m_iSizeX = iSizeX;
	m_iSizeY = iSizeY;
	m_fNoData = fNoData;
	m_iCalcMethod = iCalcMethod;
	m_fDistance = fDistance;
}
cCalcSlope::~cCalcSlope()
{
}

void cCalcSlope::FillNoData(float** ppfRetMat)
{
	for (int i = 0; i < m_iSizeX; ++i) {
	    ppfRetMat[0][i] = m_fNoData;
	    ppfRetMat[m_iSizeY-1][i] = m_fNoData;
	}
}

float cCalcSlope::CalcSlopeMethod(float* pfPrev, float* pfCurr, float* pfNext, int j)
{
    float fSlop, fDzDx, fDzDy, fTmp01;
    
    if (static_cast<int>(cCalcSlope::SlopeCalcMethod::SATO_2015) == m_iCalcMethod) {
        // 佐藤ら論文：https://www.jstage.jst.go.jp/article/jls/52/3/52_141/_pdf/-char/ja
        fDzDx = (pfCurr[j+1] - pfCurr[j-1]) / (2 * m_fDistance);
        fDzDy = (pfPrev[j] - pfNext[j]) / (2 * m_fDistance);
        fTmp01 = std::sqrt(fDzDx * fDzDx + fDzDy * fDzDy);
        fSlop = std::atan(fTmp01) * (180.0f / static_cast<float>(M_PI));
    }

	else if (static_cast<int>(cCalcSlope::SlopeCalcMethod::KAMIYA_1999) == m_iCalcMethod)
    {
        // 神谷ら論文：https://www.jstage.jst.go.jp/article/geoinformatics1990/10/2/10_2_76/_pdf/-char/ja
        fDzDx = ((pfPrev[j-1] + pfPrev[j] + pfPrev[j+1]) - (pfNext[j-1] + pfNext[j] + pfNext[j+1])) / (6 * m_fDistance);
        fDzDy = ((pfPrev[j-1] + pfCurr[j-1] + pfNext[j-1]) - (pfPrev[j+1] + pfCurr[j+1] + pfNext[j+1])) / (6 * m_fDistance);
        fTmp01 = std::sqrt(fDzDx * fDzDx + fDzDy * fDzDy);
        fSlop = std::atan(fTmp01) * (180.0f / static_cast<float>(M_PI));
    }

    else if (static_cast<int>(cCalcSlope::SlopeCalcMethod::DOBOKUKENKYUZYO_2009) == m_iCalcMethod)
    {
        // 土木研究所資料：https://www.pwri.go.jp/jpn/results/db/doken_kankoubutu/doken_shiryou/files/doken_shiryou_4150_00.pdf
        fDzDx = ((pfPrev[j-1] + 2 * pfPrev[j] + pfPrev[j+1]) - (pfNext[j-1] + 2 * pfNext[j] + pfNext[j+1])) / (8 * m_fDistance);
        fDzDy = ((pfPrev[j-1] + 2 * pfCurr[j-1] + pfNext[j-1]) - (pfPrev[j+1] + 2 * pfCurr[j+1] + pfNext[j+1])) / (8 * m_fDistance);
        fTmp01 = std::sqrt(fDzDx * fDzDx + fDzDy * fDzDy);
        fSlop = std::atan(fTmp01) * (180.0f / static_cast<float>(M_PI));
    }

    else if (static_cast<int>(cCalcSlope::SlopeCalcMethod::TODA_2018) == m_iCalcMethod)
    {
        // 戸田ら論文：https://agriknowledge.affrc.go.jp/RN/2010921420.pdf
        // 論文で参照されているArcGISの計算式：https://pro.arcgis.com/ja/pro-app/latest/tool-reference/3d-analyst/how-slope-works.htm
        fDzDx = ((pfPrev[j+1] + 2 * pfCurr[j+1] + pfNext[j+1]) * 4 - (pfPrev[j-1] + 2 * pfCurr[j-1] + pfNext[j-1]) * 4) / (8 * m_fDistance);
        fDzDy = ((pfNext[j-1] + 2 * pfNext[j] + pfNext[j+1]) * 4 - (pfPrev[j-1] + 2 * pfPrev[j] + pfPrev[j+1]) * 4) / (8 * m_fDistance);
        fTmp01 = std::sqrt(fDzDx * fDzDx + fDzDy * fDzDy);
        fSlop = std::atan(fTmp01) * (180.0f / static_cast<float>(M_PI));
    }

    // TODO:QGISの計算方法 <- 土研が最も近い
    // 参考：
    // https://groups.google.com/g/qgisshitumon01/c/Uc6VJCUi6tw
    // https://github.com/OSGeo/gdal/blob/release/2.2/gdal/apps/gdaldem_lib.cpp#L1228
    // file:///C:/Users/Owner/Downloads/download.pdf

    else
        fSlop = 0.0;
    
    return fSlop;
}

void cCalcSlope::CalculateSlope(GDALDataset* pInTif, float** ppfRetMat)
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
            
            if (std::fabs(pfCurr[j] - m_fNoData) <= std::numeric_limits<float>::epsilon()) // NoDataの場合はNoDataを設定
                ppfRetMat[i][j] = m_fNoData;
            
            else // 傾斜量を計算
	            ppfRetMat[i][j] = CalcSlopeMethod(pfPrev, pfCurr, pfNext, j);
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
