/*
 * @file    cCalcSlope.h
 * @brief   傾斜量を算出するプログラム
 *
 * @author  荒木　光一 (Kouichi Araki)
 * @date    2026/07/01
 *
 * @copyright Copyright (c) 2026 五大開発株式会社. All rights reserved.
 * @license   This project is licensed under the MIT License.
 */
#pragma once
#include <iostream>
#include <limits>
#include <math.h>
#include <gdal_priv.h>
#include <cpl_conv.h>

class cCalcSlope
{
public:
	// 傾斜量の計算方法
	enum class SlopeCalcMethod {
		SATO_2015,
		KAMIYA_1999,
		DOBOKUKENKYUZYO_2009,
		TODA_2018
	};

	// コンストラクタとデストラクタ
	cCalcSlope(int iSizeX, int iSizeY, float fNoData, int iCalcMethod, float fDistance);
	virtual ~cCalcSlope();
	// GeoTIFFを3行分のバッファで読み込みながら、傾斜量を計算
	void CalculateSlope(GDALDataset* pInTif, float** ppfRetMat);

protected:
	int m_iSizeX, m_iSizeY;		// GeoTIFFのサイズ
	int m_iCalcMethod;			// 計算方法
	float m_fNoData;			// NoData値
	float m_fDistance;			// ピクセル間の距離

	// 計算結果の配列の1行目と最終行をNoDataで埋める
	void FillNoData(float** fRetMat);

private:
	// 指定した計算方法で傾斜量を計算
	float CalcSlopeMethod(float* pfPrev, float* pfCurr, float* pfNext, int j);
};

