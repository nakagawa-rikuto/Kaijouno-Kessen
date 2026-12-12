///===Include===///
// 対応するヘッダー
#include "CSRootSignature.h"
// エンジン
#include "Engine/Graphics/Particle/ParticleCommon.h"
// Engine
#include "Engine/Core/Logger.h"
#include "Engine/Core/DXCommon.h"
// c++
#include <algorithm>
#include <cassert>
#include <thread>
#include <timeapi.h>
#include <vector>
#include <format>

namespace MiiEngine {
	///-------------------------------------------///
	/// 作成済みのルートシグネチャを返す。
	///-------------------------------------------///
	ID3D12RootSignature* CSRootSignature::GetRootSignature() const { return rootSignature_.Get(); }

	///-------------------------------------------///
	/// デストラクタ
	///-------------------------------------------///
	CSRootSignature::~CSRootSignature() {
		rootSignature_.Reset();
	}

	///-------------------------------------------///
	/// パイプラインの設定
	///-------------------------------------------///
	namespace {

		/// ===CSFFTOcean=== ///
		///-------------------------------------------///
		/// FFT 海面用のルートシグネチャを生成する。
		///-------------------------------------------///
		ComPtr<ID3D12RootSignature> TypeFFTOcean(ID3D12Device* device) {
			// UAV用のDescriptorRange (u0〜u7)
			D3D12_DESCRIPTOR_RANGE uavRange = {};
			uavRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
			uavRange.NumDescriptors = 8; // u0〜u7
			uavRange.BaseShaderRegister = 0; // u0から開始
			uavRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

			// SRV用のDescriptorRange (t0〜t2)
			D3D12_DESCRIPTOR_RANGE srvRange = {};
			srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
			srvRange.NumDescriptors = 3; // t0〜t2
			srvRange.BaseShaderRegister = 0; // t0から開始
			srvRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

			/// RootParameterの生成
			D3D12_ROOT_PARAMETER rootParameters[4] = {};

			// パラメータ0: CBV - OceanParams (b0)
			rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
			rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
			rootParameters[0].Descriptor.ShaderRegister = 0;

			// パラメータ1: Dispatch ごとに記録する ButterflyParams (b1)
			rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
			rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
			rootParameters[1].Constants.ShaderRegister = 1;
			rootParameters[1].Constants.Num32BitValues = 4;

			// パラメータ2: UAV
			rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;
			rootParameters[2].DescriptorTable.pDescriptorRanges = &uavRange;
			rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

			// パラメータ3: SRV
			rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			rootParameters[3].DescriptorTable.NumDescriptorRanges = 1;
			rootParameters[3].DescriptorTable.pDescriptorRanges = &srvRange;
			rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

			/// RootSignatureの生成
			D3D12_ROOT_SIGNATURE_DESC desc{};
			desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
			desc.pParameters = rootParameters;
			desc.NumParameters = _countof(rootParameters);
			desc.pStaticSamplers = nullptr;
			desc.NumStaticSamplers = 0;

			/// シリアライズ作成
			ComPtr<ID3DBlob> signatureBlob;
			ComPtr<ID3DBlob> errorBlob;
			HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
			if (FAILED(hr)) {
				if (errorBlob) {
					OutputDebugStringA((char*)errorBlob->GetBufferPointer());
				}
				assert(false);
				return nullptr;
			}

			// RootSignatureの生成
			ComPtr<ID3D12RootSignature> rootSignature;
			hr = device->CreateRootSignature(
				0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(),
				IID_PPV_ARGS(&rootSignature));
			assert(SUCCEEDED(hr));
			return rootSignature;
		}

		/// ===Riples=== ///
		///-------------------------------------------///
		/// 波紋シミュレーション用のルートシグネチャを生成する。
		///-------------------------------------------///
		ComPtr<ID3D12RootSignature> TypeRipples(ID3D12Device* device) {
			// UAV用のDescriptorRang
			D3D12_DESCRIPTOR_RANGE uavRange = {};
			uavRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
			uavRange.NumDescriptors = 2; // u0〜u1
			uavRange.BaseShaderRegister = 0; // u0から開始
			uavRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

			/// RootParameterの生成
			D3D12_ROOT_PARAMETER rootParameters[3] = {};

			// パラメータ0: CBV - RippleParams (b0)
			rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
			rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
			rootParameters[0].Descriptor.ShaderRegister = 0;

			// パラメーター1:CBY - RippleInjection (b1)
			rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
			rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
			rootParameters[1].Descriptor.ShaderRegister = 1;

			// パラメータ2: UAV
			rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;
			rootParameters[2].DescriptorTable.pDescriptorRanges = &uavRange;
			rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

			/// RootSignatureの生成
			D3D12_ROOT_SIGNATURE_DESC desc{};
			desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
			desc.pParameters = rootParameters;
			desc.NumParameters = _countof(rootParameters);
			desc.pStaticSamplers = nullptr;
			desc.NumStaticSamplers = 0;

			/// シリアライズ作成
			ComPtr<ID3DBlob> signatureBlob;
			ComPtr<ID3DBlob> errorBlob;
			HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
			if (FAILED(hr)) {
				if (errorBlob) {
					OutputDebugStringA((char*)errorBlob->GetBufferPointer());
				}
				assert(false);
				return nullptr;
			}

			// RootSignatureの生成
			ComPtr<ID3D12RootSignature> rootSignature;
			hr = device->CreateRootSignature(
				0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(),
				IID_PPV_ARGS(&rootSignature));
			assert(SUCCEEDED(hr));
			return rootSignature;
		}

		///-------------------------------------------///
		/// パーティクル用のルートシグネチャを生成する。
		///-------------------------------------------///
		ComPtr<ID3D12RootSignature> TypeParticle(ID3D12Device* device) {
			// 更新定数とパーティクルバッファのルートパラメーターを設定する。
			D3D12_ROOT_PARAMETER params[6]{};
			params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
			params[0].Constants.Num32BitValues = sizeof(ParticleStepConstants) / sizeof(uint32_t);
			for (UINT index = 1; index < 4; ++index) {
				params[index].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
				params[index].Descriptor.ShaderRegister = index - 1;
			}
			params[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
			params[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
			params[5].Descriptor.ShaderRegister = 3;

			D3D12_ROOT_SIGNATURE_DESC desc{};
			desc.NumParameters = _countof(params);
			desc.pParameters = params;
			ComPtr<ID3DBlob> signature;
			ComPtr<ID3DBlob> errors;
			HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, &errors);
			if (FAILED(hr)) {
				if (errors) {
					OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
				}
				assert(false);
				return nullptr;
			}
			ComPtr<ID3D12RootSignature> rootSignature;
			hr = device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(),
				IID_PPV_ARGS(&rootSignature));
			assert(SUCCEEDED(hr));
			return rootSignature;
		}

		///-------------------------------------------///
		/// 海面の泡更新用のルートシグネチャを生成する。
		///-------------------------------------------///
		ComPtr<ID3D12RootSignature> TypeOceanFoam(ID3D12Device* device) {
			// 泡の履歴と更新先をシェーダーのレジスターに対応付ける。
			D3D12_DESCRIPTOR_RANGE ranges[] = {
				{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0}, // t0 泡履歴
				{D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0}, // u0 更新先
				{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 1}, // t1, t2 FFT 変位と法線・泡
				{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 3}, // t3 波紋
			};
			D3D12_ROOT_PARAMETER params[2 + _countof(ranges)]{};
		params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		params[1].Constants.ShaderRegister = 1;
			params[1].Constants.Num32BitValues = 9;
			for (UINT i = 0; i < _countof(ranges); ++i) {
			params[i + 2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			params[i + 2].DescriptorTable = {1, &ranges[i]};
		}

		D3D12_STATIC_SAMPLER_DESC sampler{};
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.MaxAnisotropy = 1;
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
		sampler.MaxLOD = D3D12_FLOAT32_MAX;
			D3D12_STATIC_SAMPLER_DESC samplers[] = {sampler, sampler};
			samplers[1].ShaderRegister = 1;
			samplers[1].AddressU = samplers[1].AddressV = samplers[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		D3D12_ROOT_SIGNATURE_DESC desc{};
		desc.NumParameters = _countof(params);
		desc.pParameters = params;
			desc.NumStaticSamplers = _countof(samplers);
			desc.pStaticSamplers = samplers;
		ComPtr<ID3DBlob> blob;
		ComPtr<ID3DBlob> errors;
		HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors);
		if (FAILED(hr)) {
			if (errors) OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
			assert(false);
			return nullptr;
		}
		ComPtr<ID3D12RootSignature> rootSignature;
		hr = device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature));
		assert(SUCCEEDED(hr));
		return rootSignature;
	}

		///-------------------------------------------///
		/// 海面情報の照会用のルートシグネチャを生成する。
		///-------------------------------------------///
		ComPtr<ID3D12RootSignature> TypeOceanSurfaceQuery(ID3D12Device* device) {
			// 海面照会で参照するテクスチャと出力先を対応付ける。
			D3D12_DESCRIPTOR_RANGE ranges[] = {
				{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 0}, // FFT 変位と法線・泡
				{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 2}, // 波紋
			};
			D3D12_ROOT_PARAMETER params[6]{};
			params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
			params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
			params[1].Constants = {1, 0, 1};
			for (UINT i = 0; i < _countof(ranges); ++i) {
				params[i + 2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
				params[i + 2].DescriptorTable = {1, &ranges[i]};
			}
			params[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
			params[4].Descriptor.ShaderRegister = 3;
			params[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;

			D3D12_STATIC_SAMPLER_DESC sampler{};
			sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			sampler.MaxAnisotropy = 1;
			sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
			sampler.MaxLOD = D3D12_FLOAT32_MAX;
			D3D12_STATIC_SAMPLER_DESC samplers[] = {sampler, sampler};
			samplers[1].ShaderRegister = 1;
			samplers[1].AddressU = samplers[1].AddressV = samplers[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;

			D3D12_ROOT_SIGNATURE_DESC desc{_countof(params), params, _countof(samplers), samplers};
			ComPtr<ID3DBlob> blob;
			ComPtr<ID3DBlob> errors;
			HRESULT hr = D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors);
			if (FAILED(hr)) {
				if (errors) OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
				assert(false);
				return nullptr;
			}
			ComPtr<ID3D12RootSignature> rootSignature;
			hr = device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature));
			assert(SUCCEEDED(hr));
			return rootSignature;
		}

		/// ===マップに登録=== ///
		using RootSigGenerator = std::function<ComPtr<ID3D12RootSignature>(ID3D12Device*)>;
		const std::unordered_map<CSPipelineType, RootSigGenerator> kRootSignatureTable_ = {
			{CSPipelineType::Particle, TypeParticle},
			{CSPipelineType::FFTOcean,  TypeFFTOcean},
			{CSPipelineType::Ripples,	TypeRipples},
			{CSPipelineType::OceanFoam, TypeOceanFoam},
			{CSPipelineType::OceanSurfaceQuery, TypeOceanSurfaceQuery},
		};
	}

	///-------------------------------------------///
	/// ルートシグネイチャの生成
	///-------------------------------------------///
	void CSRootSignature::Create(DXCommon* dxCommon, CSPipelineType Type) {
		auto it = kRootSignatureTable_.find(Type);
		if (it != kRootSignatureTable_.end()) {
			// 直接 RootSignature を作って返す構成に変更
			rootSignature_ = it->second(dxCommon->GetDevice());
		} else {
			assert(false && "Unknown Compute PipelineType in CSRootSignature");
		}
	}
}
