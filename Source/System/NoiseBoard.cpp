#include "NoiseBoard.h"

void NoiseBoard::Emit(const Noise& noise)
{
	noises_.push_back(noise);
}

const std::vector<NoiseBoard::Noise>& NoiseBoard::GetNoises() const
{
	return noises_;
}

void NoiseBoard::Clear()
{
	noises_.clear();
}
