#pragma once
#include <iostream>
#include <gdal_priv.h>
#include <cpl_conv.h>

class cCalcSmoothing
{
public:
	// コンストラクタとデストラクタ
	cCalcSmoothing(int iSizeX, int iSizeY, float fNoData, float fDistance, int iGaussianSize, float fGaussianSigma);
	~cCalcSmoothing();
	// GeoTIFFを3行分のバッファで読み込みながら、傾斜量を計算
	void CalculateSmoothing(GDALDataset* pInTif, float** ppfRetMat);

private:
	int m_iSizeX, m_iSizeY;		// GeoTIFFのサイズ
	float m_fNoData;			// NoData値
	float m_fDistance;			// ピクセル間の距離
	int m_iGaussianSize;		// ガウシアンフィルタのカーネルサイズ
	float m_fGaussianSigma;		// ガウシアンフィルタのシグマ値

	// 平滑化のガウシアンフィルタを作成
	void CreateGaussianFilter(float** ppfGaussian);
	//
	float CalcSmoothing(float** pfInMat, int iColIndex, float** ppfGaussian, float fSumWeight);
};
