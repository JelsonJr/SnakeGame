#include "Snake.hpp"

Snake::Snake()
{
	reset();
}

void Snake::update()
{
	/*
		DEQUE/FILA: []
		ADICIONEI NO FINAL: [->]
		ADICIONEI OUTRO ITEM NO FINAL: [->, CIMA]
		VOU ATUALIZAR, PRECISO PEGAR NA ORDEM QUE EU APERTEI, LOGO, PRECISO PEGAR DO INICIO: [CIMA]
	*/

	if (!directionBuffer.empty()) {
		dir = directionBuffer.front();
		directionBuffer.pop_front();
	}
	
	for (size_t i = static_cast<size_t>(size) - 1; i > 0; --i)
	{
		pos[i] = pos[i - 1];
	}

	switch (dir)
	{
	case Direction::Right: pos[0].x++; break;
	case Direction::Left:  pos[0].x--; break;
	case Direction::Up:    pos[0].y--; break;
	case Direction::Down:  pos[0].y++; break;
	}
}

void Snake::reset()
{
	size = 3;
	dir = Direction::Right;
	directionBuffer.clear();

	for (size_t i = 0; i < size; ++i) {
		pos[i] = { static_cast<int>(size - i), 5 };
	}
}

const std::array<Position, MAX_SIZE>& Snake::getBody() const {
	return pos;
}

Position Snake::getHead() const {
	return pos[0];
}

unsigned short int Snake::getSize() const {
	return size;
}

void Snake::setDirection(Direction newDir)
{
	Direction baseDirection = directionBuffer.empty() ? dir : directionBuffer.back();

	if (!isValidDirection(newDir, baseDirection)) {
		return;
	}

	if (directionBuffer.size() >= INPUT_BUFFER_LIMIT) {
		return;
	}

	directionBuffer.push_back(newDir);
}

bool Snake::isValidDirection(Direction newDir, Direction baseDir) const {
	const bool sameDirection = newDir == baseDir;
	const bool areOpposites = newDir == opposite(baseDir);

	return !sameDirection && !areOpposites;
}

void Snake::grow()
{
	if (size >= MAX_SIZE)
	{
		return;
	}

	const std::size_t newPartIndex = static_cast<std::size_t>(size);
	const std::size_t tailIndex = newPartIndex - 1;
	pos[newPartIndex] = pos[tailIndex];

	size++;
}

// VERIFICAR REGRA: PERMITIR OU NÃO SNAKE FICAR DENTRO DE UM QUADRADO 2X2
bool Snake::checkSelfColision() const
{
	Position head = getHead();

	for (size_t i = 1; i < size; i++)
	{
		if (pos[i] == head)
		{
			return true;
		}
	}

	return false;
}