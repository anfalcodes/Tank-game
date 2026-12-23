#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cmath>
#include <iostream>
#include <string>
using namespace std;
int x = 2, y = 1;
int theta = 0;
int player2x = 28, player2y = 28;
int player2Theta = 180;
bool tanksCollided = false;
const int size1 = 31;
const int ammoPerPlayer = 5;
const int bulletCount = ammoPerPlayer * 2;
const float windowWidth = 868.f;
const float arenaHeight = 930.f;
const float headerHeight = 140.f;
const float windowHeight = headerHeight + arenaHeight;
char** ptr;
int bulletx[bulletCount] = {};
int bullety[bulletCount] = {};
int thetaarr[bulletCount] = {};
sf::Clock bulletLife[bulletCount];

// All tank directions use a separate pre-rendered sprite.  Normalize the
// angle first so callers can safely pass either positive or negative turns.
const char* tankTextureForAngle(int angle)
{
	const int direction = (angle % 360 + 360) % 360;
	switch (direction)
	{
	case 0:   return "ret0.png";
	case 45:  return "redt45.png";
	case 90:  return "rt180.png";
	case 135: return "ret135.png";
	case 180: return "rt1800.png";
	case 225: return "ret225.png";
	case 270: return "ret270.png";
	case 315: return "ret315.png";
	default:  return "Tank.png";
	}
}

const char* greenTankTextureForAngle(int angle)
{
	const int direction = (angle % 360 + 360) % 360;
	switch (direction)
	{
	case 0:   return "greentank0.png";
	case 45:  return "greentank45.png";
	case 90:  return "greentank90.png";
	case 135: return "greentank135.png";
	case 180: return "greentank180.png";
	case 225: return "greentank225.png";
	case 270: return "greentank270.png";
	case 315: return "greentank315.png";
	default:  return "greentank0.png";
	}
}
//bool v_wall(int i)
//{
//	if (!(bulletx[i] == -1 || bullety[i] == -1))
//	{
//		if (ptr[bulletx[i] + 1][bullety[i]] == '#' && ptr[bulletx[i] - 1][bullety[i]] == '#')
//		{
//			return true;
//		}
//		return false;
//	}
//}
//bool h_wall(int i) 
//{ 
//	if (!(bulletx[i] == -1 || bullety[i] == -1))
//		if (ptr[bulletx[i]][bullety[i] + 1] == '#' && ptr[bulletx[i]][bullety[i] - 1] == '#')
//		{
//			return true; 
//		}
//		
//	return false; 
//}
//bool corner(int i)
//{
//	int count = 0;
//	if (ptr[bulletx[i]][bullety[i]] == '#')
//	{
//		if (bulletx[i] == 0 && bullety[i] == 0)
//		{
//			return true;
//		}
//		else if (bulletx[i] == 0 && bullety[i] == 31)
//		{
//			return true;
//		}
//		else if (bulletx[i] == 30 && bullety[i] == 0)
//		{
//			return true;
//		}
//		else if (bulletx[i] == 30 && bullety[i] == 30)
//		{
//			return true;
//		}
//		else
//		{	
//			if(ptr[bulletx[i] - 1][bullety[i]] == '#')
//			{
//				count += 1;
//			}
//			if (ptr[bulletx[i]][bullety[i] + 1] == '#')
//			{
//				count += 1;
//			}
//			if (ptr[bulletx[i]][bullety[i] - 1] == '#')
//			{
//				count += 1;
//			}
//			if (ptr[bulletx[i] - 1][bullety[i]] == '#')
//			{
//				count += 1;
//			}
//			if (count == 1 || count==2 || count==3)
//			{
//				return true;
//			}
//			
//		}
//	}
//	return false;
//}
int free_bullet(int player)
{
	const int firstBullet = player * ammoPerPlayer;
	const int endBullet = firstBullet + ammoPerPlayer;
	for (int i = firstBullet; i < endBullet; i++)
	{
		if (bulletx[i] < 0 || bullety[i] < 0)
		{
			return i;
		}
	}
	return -1;
}
bool isWall(int row, int col)
{
	if (row < 0 || row >= size1 || col < 0 || col >= size1)
		return true;

	return ptr[row][col] == '#';
}

void moveTank(int& tankX, int& tankY, int tankTheta, bool forward,
	int otherTankX, int otherTankY)
{
	int rowStep = 0;
	int colStep = 0;
	const int direction = (tankTheta % 360 + 360) % 360;
	if (direction == 0) rowStep = -1;
	else if (direction == 45) { rowStep = -1; colStep = 1; }
	else if (direction == 90) colStep = 1;
	else if (direction == 135) { rowStep = 1; colStep = 1; }
	else if (direction == 180) rowStep = 1;
	else if (direction == 225) { rowStep = 1; colStep = -1; }
	else if (direction == 270) colStep = -1;
	else if (direction == 315) { rowStep = -1; colStep = -1; }

	if (!forward) { rowStep = -rowStep; colStep = -colStep; }
	const int nextY = tankY + rowStep;
	const int nextX = tankX + colStep;
	if (nextX == otherTankX && nextY == otherTankY)
	{
		tanksCollided = true;
		return;
	}

	if (isWall(nextY, nextX))
		return;

	tankX = nextX;
	tankY = nextY;
	// The two portal pairs work identically for both players.
	if (tankX == 1 && tankY == 1) { tankX = 29; tankY = 28; }
	else if (tankX == 29 && tankY == 29) { tankX = 2; tankY = 2; }
	else if (tankX == 9 && tankY == 29) { tankX = 17; tankY = 6; }
	else if (tankX == 16 && tankY == 6) { tankX = 8; tankY = 28; }
}

// Bullets leave one tile in front of the destination portal.  This keeps the
// bullet aligned with the portal's row/column (or diagonal) and preserves its
// direction instead of using the tank's fixed portal-exit tile.
void moveBulletThroughPortal(int i)
{
	if (bulletx[i] < 0 || bullety[i] < 0)
		return;

	int destinationRow = -1;
	int destinationCol = -1;
	if (bullety[i] == 1 && bulletx[i] == 1)
	{
		destinationRow = 29;
		destinationCol = 29;
	}
	else if (bullety[i] == 29 && bulletx[i] == 29)
	{
		destinationRow = 1;
		destinationCol = 1;
	}
	else if (bullety[i] == 9 && bulletx[i] == 29)
	{
		destinationRow = 6;
		destinationCol = 16;
	}
	else if (bullety[i] == 16 && bulletx[i] == 6)
	{
		destinationRow = 29;
		destinationCol = 9;
	}
	else
	{
		return;
	}

	int rowStep = 0;
	int colStep = 0;
	switch ((thetaarr[i] % 360 + 360) % 360)
	{
	case 0:   rowStep = -1; break;
	case 45:  rowStep = -1; colStep = 1; break;
	case 90:  colStep = 1; break;
	case 135: rowStep = 1; colStep = 1; break;
	case 180: rowStep = 1; break;
	case 225: rowStep = 1; colStep = -1; break;
	case 270: colStep = -1; break;
	case 315: rowStep = -1; colStep = -1; break;
	}

	bulletx[i] = destinationRow + rowStep;
	bullety[i] = destinationCol + colStep;
}

void setDiagonalAngle(int i, int rowMove, int colMove)
{
	if (rowMove == -1 && colMove == 1)
		thetaarr[i] = 45;     // up-right
	else if (rowMove == -1 && colMove == -1)
		thetaarr[i] = 315;    // up-left
	else if (rowMove == 1 && colMove == 1)
		thetaarr[i] = 135;    // down-right
	else if (rowMove == 1 && colMove == -1)
		thetaarr[i] = 225;    // down-left
}

bool moveDiagonalBullet(int i, int rowMove, int colMove)
{
	int row = bulletx[i];
	int col = bullety[i];

	// Tile where the diagonal bullet wants to go.
	int nextRow = row + rowMove;
	int nextCol = col + colMove;

	// No collision: move normally.
	if (!isWall(nextRow, nextCol))
	{
		bulletx[i] = nextRow;
		bullety[i] = nextCol;
		return false;
	}

	// Check above/below path and left/right path separately.
	bool horizontalHit = isWall(row + rowMove, col);
	bool verticalHit = isWall(row, col + colMove);

	if (horizontalHit)
		rowMove = -rowMove;

	if (verticalHit)
		colMove = -colMove;

	if (!horizontalHit && !verticalHit)
{
    // We struck the corner of the next wall tile.
    // Check whether that wall tile continues horizontally or vertically.
    bool wallContinuesHorizontal =
        isWall(nextRow, nextCol - 1) ||
        isWall(nextRow, nextCol + 1);

    bool wallContinuesVertical =
        isWall(nextRow - 1, nextCol) ||
        isWall(nextRow + 1, nextCol);

    if (wallContinuesHorizontal && !wallContinuesVertical)
    {
        // It is the end of a horizontal wall.
        // Reverse only up/down motion.
        rowMove = -rowMove;
    }
    else if (wallContinuesVertical && !wallContinuesHorizontal)
    {
        // It is the end of a vertical wall.
        // Reverse only left/right motion.
        colMove = -colMove;
    }
    else
    {
        // Actual corner, crossing, or isolated wall block:
        // reverse both components.
        rowMove = -rowMove;
        colMove = -colMove;
    }
}

	setDiagonalAngle(i, rowMove, colMove);

	// Stay on the current empty tile for this frame.
	return true;
}
//void Reload_bullet()
//{
//	for (int i = 0;i < 5;i++)
//	{
//		if (bulletx[i] >= 0 && bullety[i] >= 0)
//		{
//			if (ptr[bulletx[i]][bullety[i]] == '#')
//			{
//
//
//				if (thetaarr[i] == 0)
//				{
//					thetaarr[i] -= 180;
//				}
//				else if (thetaarr[i] == -180)
//				{
//					thetaarr[i]+=180;
//				}
//				else if (thetaarr[i] == 90)
//				{
//					thetaarr[i] -= 180;
//				}
//				else if (thetaarr[i] == -90)
//				{
//					thetaarr[i] += 180;
//				}
//				else if (thetaarr[i] == 180)
//				{
//					thetaarr[i] -= 180;
//				}
//				else if (thetaarr[i] == 270)
//				{
//					thetaarr[i] -= 180;
//				}
//				else if (thetaarr[i] == 45)
//				{ 
//					cout << "45" << " ";
//					/*if (corner(i))
//					{
//						thetaarr[i] = 225;
//					}*/
//					if (h_wall(i))
//					{ 
//						
//						cout << "HORIZONTAL"<<" ";
//						cout << "anfal";
//						thetaarr[i] = 135;
//					}
//					else if(v_wall(i))
//					{ 
//						cout<<"vertical"<<" ";
//						cout << "HAMZA";
//						thetaarr[i] = 315; 
//					}
//					
//				}
//				else if (thetaarr[i] == 315)
//				{
//					cout << "315";
//					/*if (corner(i))
//					{
//						cout << "anfal";
//						thetaarr[i] = 135;
//					}*/
//					if (h_wall(i))
//					{
//						cout << "315 h"<<" ";
//						thetaarr[i] = 225;
//					}
//					else if (v_wall(i))
//					{
//						cout << "315 v"<< " ";
//						thetaarr[i] = 45;
//					}
//					
//				}
//				else if (thetaarr[i] == 225)
//				{
//					cout << "225";
//					/*if (corner(i))
//					{
//						cout << "Hello";
//						thetaarr[i] = 45;
//					}*/
//					if (h_wall(i))
//					{
//						cout << "225 h"<<" ";
//						thetaarr[i]=315;
//					}
//					else if (v_wall(i))
//					{
//						cout << "225 v"<<" ";
//						thetaarr[i]=135;
//					}
//				}
//				else if (thetaarr[i] ==135)
//				{
//					cout << "135";
//					/*if (corner(i))
//					{
//						thetaarr[i] = 315;
//					}*/
//					if (h_wall(i))
//					{
//						cout << "135 h"<<" ";
//						thetaarr[i] = 45;
//					}
//					else if (v_wall(i))
//					{
//						cout << "135 v"<<" ";
//						thetaarr[i] = 225;
//					}
//
//				}
//			
//
//				else
//				{
//					cout << "REMOVE BULLET"<<endl;
//					thetaarr[i] = -1;
//					bulletx[i] = -1;
//					bullety[i] = -1;
//				}
//			}
//		}
//		
//	}
//}
bool Reload_bullet()
{
	bool bounced = false;
	// Check both players' projectile slots so straight shots bounce consistently.
	for (int i = 0; i < bulletCount; i++)
	{
		if (bulletx[i] < 0 || bullety[i] < 0)
			continue;

		// This function is now only for straight bullets
		// which still move into a wall before bouncing.
		if (ptr[bulletx[i]][bullety[i]] == '#')
		{
			if (thetaarr[i] == 0)
			{
				thetaarr[i] = 180;       // up -> down
				bounced = true;
			}
			else if (thetaarr[i] == 180 || thetaarr[i] == -180)
			{
				thetaarr[i] = 0;         // down -> up
				bounced = true;
			}
			else if (thetaarr[i] == 90 || thetaarr[i] == -270)
			{
				thetaarr[i] = 270;       // right -> left
				bounced = true;
			}
			else if (thetaarr[i] == 270 || thetaarr[i] == -90)
			{
				thetaarr[i] = 90;        // left -> right
				bounced = true;
			}
		}
	}
	return bounced;
}
void MakeMap()
{
	ptr = new char* [size1];
	for (int i = 0;i < size1;i++)
	{
		ptr[i] = new char[size1];
	}
	for (int i = 0;i < size1;i++)
	{
		for (int j = 0;j < size1;j++)
		{
			if (i == 0 || j == 0 || i == size1 - 1 || j == size1 - 1)
			{
				ptr[i][j] = '#';
			}
			else
			{
				ptr[i][j] = ' ';
			}
		}
	}
	for (int i = 0;i < size1;i++)
	{
		for (int j = 0;j < size1;j++)
		{
			if (i == 5 && ((j >= 1 && j <= 5) || (j == 10) || (j >= 15 && j <= 20)))
			{
				ptr[i][j] = '#';
			}
			if (j == 5 && ((i >= 5 && i <= 10) || (i >= 20 && i <= 25)))
			{
				ptr[i][j] = '#';
			}
			if (j == 10 && ((i >= 1 && i <= 15) || (i == 25)))
			{
				ptr[i][j] = '#';
			}
			if (j == 15 && ((i >= 5 && i <= 9) || (i == 15)))
			{
				ptr[i][j] = '#';
			}
			if (i == 15 && ((j >= 1 && j <= 5) || (j >= 10 && j <= 25)))
			{
				ptr[i][j] = '#';
			}
			if (i == 20 && (j == 5 || (j >= 10 && j <= 14) || (j >= 23 && j <= 29)))
			{
				ptr[i][j] = '#';
			}
			if (i == 25 && ((j >= 5 && j <= 14) || (j >= 24 && j <= 29)))
			{
				ptr[i][j] = '#';
			}
			if (j == 10 && (i >= 20 && i <= 29))
			{
				ptr[i][j] = '#';
			}
			if (j == 19 && ((i >= 25 && i <= 29)))
			{
				ptr[i][j] = '#';
			}
			if (j == 25 && ((i >= 9 && i <= 15)))
			{
				ptr[i][j] = '#';
			}
			if (i == 9 && ((j >= 20 && j <= 25) || (j == 15)))
			{
				ptr[i][j] = '#';
			}
			if (i == 8 && j==8)
			{
				ptr[i][j] = '#';
			}
			if (j == 20 && ((i >= 5 && i <= 9)))
			{
				ptr[i][j] = '#';
			}
			if (j == 27 && (i >= 1 && i <= 4))
			{
				ptr[i][j] = '#';
			}
			if (j == 28 && (i >= 1 && i <= 4))
			{
				ptr[i][j] = '#';
			}
			if (j == 29 && (i >= 1 && i <= 4))
			{
				ptr[i][j] = '#';
			}

		}
	}

}
void move_player(char input)
{
	ptr[x][y] = ' ';
	if (input == 'a')
	{
		theta -= 30;
		if (theta < -210)
		{
			theta = 0;
		}
	}
	else if (input == 'd')
	{
		theta += 30;
		if (theta > 210)
		{
			theta = 0;
		}
	}
	else if (input == 'w')
	{
		if (theta == 0)
		{
			x--;
			if (ptr[x][y] == '#')
			{
				x++;
			}
		}
		else if (theta == 30)
		{
			x--;
			y++;
			if (ptr[x][y] == '#')
			{
				x++;
				y--;
			}
		}
		else if (theta == 60)
		{
			y++;
			if (ptr[x][y] == '#')
			{
				y--;
			}
		}
		else if (theta == 90)
		{
			x++;
			y++;
			if (ptr[x][y] == '#')
			{
				x--;
				y--;
			}
		}
		else if (theta == 120)
		{
			x++;
			if (ptr[x][y] == '#')
			{
				x--;
			}
		}
		else if (theta == 150)
		{
			x++;
			y--;
			if (ptr[x][y] == '#')
			{
				x--;
				y++;
			}
		}
		else if (theta == 180)
		{
			y--;
			if (ptr[x][y] == '#')
			{
				y++;
			}
		}
		else if (theta == 210)
		{
			x--;
			y--;
			if (ptr[x][y] == '#')
			{
				x++;
				y++;
			}
		}
		else if (theta == -30)
		{
			x--;
			y--;
			if (ptr[x][y] == '#')
			{
				x++;
				y++;
			}
		}
		else if (theta == -60)
		{
			y--;
			if (ptr[x][y] == '#')
			{
				y++;
			}
		}
		else if (theta == -90)
		{
			x++;
			y--;
			if (ptr[x][y] == '#')
			{
				x--;
				y++;
			}
		}
		else if (theta == -120)
		{
			x++;
			if (ptr[x][y] == '#')
			{
				x--;
			}
		}
		else if (theta == -150)
		{
			x++;
			y++;
			if (ptr[x][y] == '#')
			{
				x--;
				y--;
			}
		}
		else if (theta == -180)
		{
			y++;
			if (ptr[x][y] == '#')
			{
				y--;
			}
		}
		else if (theta == -210)
		{
			x--;
			y++;
			if (ptr[x][y] == '#')
			{
				x++;
				y--;
			}
		}
	}

	else if (input == 's')
	{
		if (theta == 0)
		{
			x++;
			if (ptr[x][y] == '#')
			{
				x--;
			}
		}
		else if (theta == 30)
		{
			x++;
			y--;
			if (ptr[x][y] == '#')
			{
				x--;
				y++;
			}
		}
		else if (theta == 60)
		{
			y--;
			if (ptr[x][y] == '#')
			{
				y++;
			}
		}
		else if (theta == 90)
		{
			x--;
			y--;
			if (ptr[x][y] == '#')
			{
				x++;
				y++;
			}
		}
		else if (theta == 120)
		{
			x--;
			if (ptr[x][y] == '#')
			{
				x++;
			}
		}
		else if (theta == 150)
		{
			x++;
			y++;
			if (ptr[x][y] == '#')
			{
				x--;
				y--;
			}
		}
		else if (theta == 180)
		{
			y++;
			if (ptr[x][y] == '#')
			{
				y--;
			}
		}
		else if (theta == 210)
		{
			x++;
			y++;
			if (ptr[x][y] == '#')
			{
				x--;
				y--;
			}
		}
		else if (theta == -30)
		{
			x++;
			y++;
			if (ptr[x][y] == '#')
			{
				x--;
				y--;
			}
		}
		else if (theta == -60)
		{
			y++;
			if (ptr[x][y] == '#')
			{
				y--;
			}
		}
		else if (theta == -90)
		{
			x--;
			y++;
			if (ptr[x][y] == '#')
			{
				x++;
				y--;
			}
		}
		else if (theta == -120)
		{
			x--;
			if (ptr[x][y] == '#')
			{
				x++;
			}
		}
		else if (theta == -150)
		{
			x--;
			y--;
			if (ptr[x][y] == '#')
			{
				x++;
				y++;
			}
		}
		else if (theta == -180)
		{
			y--;
			if (ptr[x][y] == '#')
			{
				y++;
			}
		}
		else if (theta == -210)
		{
			x++;
			y--;
			if (ptr[x][y] == '#')
			{
				x--;
				y++;
			}
		}
	}
	input = ' ';
}
void removeBullets()
{
	for (int i = 0; i < bulletCount; i++)
	{
		if (bulletx[i] >= 0 && bullety[i] >= 0)
		{
			if (bulletLife[i].getElapsedTime().asSeconds() >= 10.0f)
			{
				bulletx[i] = -1;
				bullety[i] = -1;
				thetaarr[i] = -1;
			}
		}
	}
}
bool tankDestroyed(int tankX, int tankY)
{
	for (int i = 0; i < bulletCount; i++)
	{
		if (bulletx[i] == tankY && bullety[i] == tankX)
		{
			return true;
		}
	}

	return false;
}

void drawRoundedRectangle(sf::RenderWindow& window, const sf::FloatRect& bounds,
	float radius, const sf::Color& color)
{
	radius = min(radius, min(bounds.width, bounds.height) / 2.f);
	sf::RectangleShape horizontal(sf::Vector2f(bounds.width - 2.f * radius, bounds.height));
	horizontal.setPosition(bounds.left + radius, bounds.top);
	horizontal.setFillColor(color);
	window.draw(horizontal);

	sf::RectangleShape vertical(sf::Vector2f(bounds.width, bounds.height - 2.f * radius));
	vertical.setPosition(bounds.left, bounds.top + radius);
	vertical.setFillColor(color);
	window.draw(vertical);

	for (const sf::Vector2f& center : {
		sf::Vector2f(bounds.left + radius, bounds.top + radius),
		sf::Vector2f(bounds.left + bounds.width - radius, bounds.top + radius),
		sf::Vector2f(bounds.left + radius, bounds.top + bounds.height - radius),
		sf::Vector2f(bounds.left + bounds.width - radius, bounds.top + bounds.height - radius) })
	{
		sf::CircleShape corner(radius);
		corner.setPosition(center.x - radius, center.y - radius);
		corner.setFillColor(color);
		window.draw(corner);
	}
}

void drawNeonWall(sf::RenderWindow& window, float left, float top)
{
	const sf::Color neon(106, 82, 255);
	// Layered tiles create a static neon outline and dark metallic core.
	sf::RectangleShape glow(sf::Vector2f(34.f, 36.f));
	glow.setPosition(left - 3.f, top - 3.f);
	glow.setFillColor(sf::Color(neon.r, neon.g, neon.b, 60));
	window.draw(glow);

	sf::RectangleShape neonFrame(sf::Vector2f(28.f, 30.f));
	neonFrame.setPosition(left, top);
	neonFrame.setFillColor(neon);
	window.draw(neonFrame);

	sf::RectangleShape core(sf::Vector2f(24.f, 26.f));
	core.setPosition(left + 2.f, top + 2.f);
	core.setFillColor(sf::Color(7, 20, 52));
	window.draw(core);

	sf::RectangleShape highlight(sf::Vector2f(21.f, 2.f));
	highlight.setPosition(left + 3.f, top + 3.f);
	highlight.setFillColor(sf::Color(255, 64, 221, 210));
	window.draw(highlight);

}

void drawNeonPortal(sf::RenderWindow& window, sf::Sprite& portal,
	float left, float top, float animationTime)
{
	const float pulse = (std::sin(animationTime * 4.f + left * .04f + top * .03f) + 1.f) / 2.f;
	const float glowRadius = 19.f + pulse * 7.f;
	sf::CircleShape outerGlow(glowRadius);
	outerGlow.setPosition(left + 14.f - glowRadius, top + 15.f - glowRadius);
	outerGlow.setFillColor(sf::Color(151, 61, 255, static_cast<sf::Uint8>(45.f + 70.f * pulse)));
	window.draw(outerGlow);

	sf::CircleShape innerGlow(13.f + pulse * 3.f);
	innerGlow.setPosition(left + 1.f - pulse * 3.f, top + 2.f - pulse * 3.f);
	innerGlow.setFillColor(sf::Color(54, 218, 255, static_cast<sf::Uint8>(75.f + 70.f * pulse)));
	window.draw(innerGlow);

	const float portalScale = 0.92f + pulse * 0.14f;
	portal.setColor(sf::Color(210, 106, 255));
	portal.setScale(portalScale, portalScale);
	portal.setOrigin(14.f, 15.f);
	portal.setRotation(animationTime * 35.f + left * .15f);
	portal.setPosition(left + 14.f, top + 15.f);
	window.draw(portal);
}

void drawGameplayBackground(sf::RenderWindow& window, float animationTime)
{
	sf::RectangleShape background(sf::Vector2f(windowWidth, arenaHeight));
	background.setPosition(0.f, headerHeight);
	background.setFillColor(sf::Color(3, 9, 28));
	window.draw(background);

	// Subtle grid lines add depth without competing with the maze and tanks.
	for (int column = 0; column < 868; column += 56)
	{
		sf::RectangleShape line(sf::Vector2f(1.f, arenaHeight));
		line.setPosition(static_cast<float>(column), headerHeight);
		const sf::Uint8 alpha = static_cast<sf::Uint8>(18.f + 14.f *
			((std::sin(animationTime * 2.f + column * .03f) + 1.f) / 2.f));
		line.setFillColor(sf::Color(102, 76, 255, alpha));
		window.draw(line);
	}
	for (int row = 0; row < 930; row += 60)
	{
		sf::RectangleShape line(sf::Vector2f(windowWidth, 1.f));
		line.setPosition(0.f, headerHeight + static_cast<float>(row));
		const sf::Uint8 alpha = static_cast<sf::Uint8>(18.f + 14.f *
			((std::sin(animationTime * 2.f + row * .03f) + 1.f) / 2.f));
		line.setFillColor(sf::Color(44, 224, 255, alpha));
		window.draw(line);
	}
}

// Neon menu buttons use layered, rounded shapes to create a glow without a shader.
void drawMenuButton(sf::RenderWindow& window, const sf::Font& font,
	const sf::FloatRect& bounds, const sf::String& label, bool selected, bool hovered, bool pressed)
{
	const bool active = selected || hovered;
	const sf::Color neon = pressed ? sf::Color(255, 70, 220) : sf::Color(40, 230, 255);
	const int glowAlpha = active ? 95 : 35;
	drawRoundedRectangle(window, sf::FloatRect(bounds.left - 9.f, bounds.top - 9.f,
		bounds.width + 18.f, bounds.height + 18.f), 28.f, sf::Color(neon.r, neon.g, neon.b, glowAlpha / 3));
	drawRoundedRectangle(window, sf::FloatRect(bounds.left - 4.f, bounds.top - 4.f,
		bounds.width + 8.f, bounds.height + 8.f), 23.f, sf::Color(neon.r, neon.g, neon.b, glowAlpha));
	drawRoundedRectangle(window, bounds, 19.f, neon);
	drawRoundedRectangle(window, sf::FloatRect(bounds.left + 2.f, bounds.top + 2.f,
		bounds.width - 4.f, bounds.height - 4.f), 17.f,
		active ? sf::Color(9, 52, 79, 238) : sf::Color(5, 18, 39, 235));

	sf::Text text(label, font, 30);
	text.setStyle(sf::Text::Bold);
	text.setFillColor(active ? sf::Color::White : sf::Color(205, 248, 255));
	text.setOutlineColor(sf::Color(0, 17, 35));
	text.setOutlineThickness(1.f);
	sf::FloatRect textBounds = text.getLocalBounds();
	text.setPosition(bounds.left + (bounds.width - textBounds.width) / 2.f - textBounds.left,
		bounds.top + (bounds.height - textBounds.height) / 2.f - textBounds.top - 2.f);
	window.draw(text);
}

void drawMatchHeader(sf::RenderWindow& window, const sf::Font& font,
	const string& player1Name, const string& player2Name, int player1Wins, int player2Wins)
{
	sf::RectangleShape header(sf::Vector2f(windowWidth, headerHeight));
	header.setFillColor(sf::Color(5, 15, 42));
	window.draw(header);
	sf::RectangleShape divider(sf::Vector2f(windowWidth, 3.f));
	divider.setPosition(0.f, headerHeight - 3.f);
	divider.setFillColor(sf::Color(40, 230, 255));
	window.draw(divider);

	auto drawPlayer = [&](const string& name, const string& label, float centerX, const sf::Color& accent)
	{
		sf::Text title(label, font, 17);
		title.setFillColor(accent);
		sf::FloatRect titleBounds = title.getLocalBounds();
		title.setPosition(centerX - titleBounds.width / 2.f - titleBounds.left, 27.f);
		window.draw(title);
		sf::Text playerName(name, font, 27);
		playerName.setStyle(sf::Text::Bold);
		playerName.setFillColor(sf::Color::White);
		sf::FloatRect nameBounds = playerName.getLocalBounds();
		playerName.setPosition(centerX - nameBounds.width / 2.f - nameBounds.left, 51.f);
		window.draw(playerName);
	};
	drawPlayer(player1Name, "PLAYER 1", 145.f, sf::Color(255, 92, 118));
	drawPlayer(player2Name, "PLAYER 2", windowWidth - 145.f, sf::Color(93, 238, 176));

	sf::Text roundLabel("BEST OF 3", font, 17);
	roundLabel.setFillColor(sf::Color(183, 212, 255));
	sf::FloatRect labelBounds = roundLabel.getLocalBounds();
	roundLabel.setPosition(windowWidth / 2.f - labelBounds.width / 2.f - labelBounds.left, 24.f);
	window.draw(roundLabel);
	for (int i = 0; i < 3; ++i)
	{
		auto drawRoundLight = [&](float left, bool lit, const sf::Color& onColor)
		{
			const sf::Color fill = lit ? onColor : sf::Color(23, 40, 71);
			if (lit)
			{
				sf::CircleShape glow(22.f);
				glow.setPosition(left - 7.f, 66.f);
				glow.setFillColor(sf::Color(fill.r, fill.g, fill.b, 80));
				window.draw(glow);
			}
			sf::CircleShape circle(15.f);
			circle.setPosition(left, 73.f);
			circle.setFillColor(fill);
			circle.setOutlineColor(lit ? sf::Color::White : sf::Color(90, 118, 160));
			circle.setOutlineThickness(1.f);
			window.draw(circle);
		};
		// Every player owns three independent lights. A light turns on for each
		// round that player wins; drawn rounds award no light.
		drawRoundLight(205.f + i * 38.f, i < player1Wins, sf::Color(255, 92, 118));
		drawRoundLight(548.f + i * 38.f, i < player2Wins, sf::Color(93, 238, 176));
	}
}

int main()
{
	for (int i = 0; i < bulletCount; ++i)
	{
		bulletx[i] = -1;
		bullety[i] = -1;
		thetaarr[i] = -1;
	}
	MakeMap();
	char input = ' ';
	// Create a window
	sf::RenderWindow window(sf::VideoMode(static_cast<unsigned int>(windowWidth),
		static_cast<unsigned int>(windowHeight)), "Tank Trouble");
	window.setFramerateLimit(60);

	// Arial is included with Windows, which is the target platform for this project.
	sf::Font menuFont;
	if (!menuFont.loadFromFile("C:/Windows/Fonts/arial.ttf"))
	{
		cout << "Unable to load menu font." << endl;
	}
	enum class Screen { Menu, NameEntry, Instructions, Playing, Results };
	Screen screen = Screen::Menu;
	const int winsToFinishMatch = 3;
	int player1Wins = 0;
	int player2Wins = 0;
	string player1Name = "Player 1";
	string player2Name = "Player 2";
	int activeNameField = 0;
	int selectedMenuItem = 0;
	const sf::FloatRect playButton(294.f, 390.f, 280.f, 68.f);
	const sf::FloatRect instructionsButton(294.f, 480.f, 280.f, 68.f);
	const sf::FloatRect quitButton(294.f, 570.f, 280.f, 68.f);
	const sf::FloatRect restartButton(184.f, 660.f, 230.f, 68.f);
	const sf::FloatRect resultsQuitButton(454.f, 660.f, 230.f, 68.f);

	// The supplied artwork is scaled to cover the menu without stretching it.
	sf::Texture menuBackgroundTexture;
	sf::Sprite menuBackground;
	if (menuBackgroundTexture.loadFromFile("mainmenu.png"))
	{
		menuBackground.setTexture(menuBackgroundTexture);
		const sf::Vector2u imageSize = menuBackgroundTexture.getSize();
		const float scaleX = windowWidth / static_cast<float>(imageSize.x);
		const float scaleY = windowHeight / static_cast<float>(imageSize.y);
		const float scale = scaleX > scaleY ? scaleX : scaleY;
		menuBackground.setScale(scale, scale);
		menuBackground.setPosition((windowWidth - imageSize.x * scale) / 2.f,
			(windowHeight - imageSize.y * scale) / 2.f);
	}
	else
	{
		cout << "Unable to load menu background image." << endl;
	}

	sf::Texture backgoundTex;
	backgoundTex.loadFromFile("backgound.jpg");
	sf::Sprite Sp_background(backgoundTex);

	sf::Texture WallTex;
	WallTex.loadFromFile("newwall.jpeg");
	sf::Sprite Wall(WallTex);

	sf::Texture Tanktex;
	Tanktex.loadFromFile("Tank.png");
	sf::Sprite Tank(Tanktex);
	sf::Texture Tank2tex;
	Tank2tex.loadFromFile("greentank180.png");
	sf::Sprite Tank2(Tank2tex);
	sf::Clock bulletMovementClock;
	sf::Clock animationClock;

	sf::Texture bullet;
	bullet.loadFromFile("bullet.png");
	sf::Sprite Bullet(bullet);

	sf::Texture portal;
	portal.loadFromFile("portalll.png");
	sf::Sprite Portal(portal);

	sf::SoundBuffer fireSoundBuffer;
	if (!fireSoundBuffer.loadFromFile("bulletfiresfx.ogg"))
	{
		cout << "Unable to load fire sound." << endl;
	}
	sf::Sound fireSound(fireSoundBuffer);
	fireSound.setVolume(50.f);

	sf::SoundBuffer bulletBounceSoundBuffer;
	if (!bulletBounceSoundBuffer.loadFromFile("BulletBounce.ogg"))
	{
		cout << "Unable to load bullet bounce sound." << endl;
	}
	sf::Sound bulletBounceSound(bulletBounceSoundBuffer);
	bulletBounceSound.setVolume(50.f);

	sf::SoundBuffer tankExplosionSoundBuffer;
	if (!tankExplosionSoundBuffer.loadFromFile("TankExplosion.ogg"))
	{
		cout << "Unable to load tank explosion sound." << endl;
	}
	sf::Sound tankExplosionSound(tankExplosionSoundBuffer);
	tankExplosionSound.setVolume(65.f);

	sf::Music backgroundMusic;
	if (!backgroundMusic.openFromFile("bgmusic.ogg"))
	{
		cout << "Unable to load background music." << endl;
	}
	else
	{
		backgroundMusic.setLoop(true);
		backgroundMusic.setVolume(15.f);
		backgroundMusic.play();
	}

	auto resetRound = [&]()
	{
		x = 2;
		y = 1;
		theta = 0;
		player2x = 28;
		player2y = 28;
		player2Theta = 180;
		tanksCollided = false;
		for (int i = 0; i < bulletCount; ++i)
		{
			bulletx[i] = -1;
			bullety[i] = -1;
			thetaarr[i] = -1;
		}
		bulletMovementClock.restart();
	};

	auto startMatch = [&]()
	{
		player1Wins = 0;
		player2Wins = 0;
		resetRound();
		screen = Screen::Playing;
		if (backgroundMusic.getStatus() != sf::SoundSource::Playing)
			backgroundMusic.play();
	};

	auto showNameEntry = [&]()
	{
		player1Name = "";
		player2Name = "";
		activeNameField = 0;
		screen = Screen::NameEntry;
	};


	// Main game loop
	bool resultsMouseWasDown = false;
	while (window.isOpen())
	{
		// Handle events
		sf::Event event;
		while (window.pollEvent(event))
		{
			if (event.type == sf::Event::Closed)
				window.close();
			else if (screen != Screen::Playing)
			{
				if (screen == Screen::NameEntry && event.type == sf::Event::TextEntered)
				{
					string& activeName = activeNameField == 0 ? player1Name : player2Name;
					if (event.text.unicode >= 32 && event.text.unicode < 127 && activeName.size() < 16)
						activeName += static_cast<char>(event.text.unicode);
				}
				if (event.type == sf::Event::MouseButtonReleased &&
					event.mouseButton.button == sf::Mouse::Left)
				{
					sf::Vector2f mousePosition(static_cast<float>(event.mouseButton.x),
						static_cast<float>(event.mouseButton.y));
					if (screen == Screen::Menu)
					{
						if (playButton.contains(mousePosition)) showNameEntry();
						else if (instructionsButton.contains(mousePosition)) screen = Screen::Instructions;
						else if (quitButton.contains(mousePosition)) window.close();
					}
					else if (screen == Screen::Results)
					{
						if (restartButton.contains(mousePosition)) startMatch();
						else if (resultsQuitButton.contains(mousePosition)) window.close();
					}
				}
				else if (event.type == sf::Event::KeyPressed)
				{
					if (screen == Screen::NameEntry)
					{
						string& activeName = activeNameField == 0 ? player1Name : player2Name;
						if (event.key.code == sf::Keyboard::BackSpace && !activeName.empty()) activeName.pop_back();
						else if (event.key.code == sf::Keyboard::Tab) activeNameField = 1 - activeNameField;
						else if (event.key.code == sf::Keyboard::Escape) screen = Screen::Menu;
						else if (event.key.code == sf::Keyboard::Enter)
						{
							if (activeNameField == 0) activeNameField = 1;
							else
							{
								if (player1Name.empty()) player1Name = "Player 1";
								if (player2Name.empty()) player2Name = "Player 2";
								startMatch();
							}
						}
					}
					else if (screen == Screen::Instructions && event.key.code == sf::Keyboard::Escape)
					{
						screen = Screen::Menu;
					}
					else if (screen == Screen::Results && event.key.code == sf::Keyboard::Escape) window.close();
					else if (screen == Screen::Results && event.key.code == sf::Keyboard::Enter) startMatch();
					else if (screen == Screen::Menu)
					{
						if (event.key.code == sf::Keyboard::Up)
							selectedMenuItem = (selectedMenuItem + 2) % 3;
						else if (event.key.code == sf::Keyboard::Down)
							selectedMenuItem = (selectedMenuItem + 1) % 3;
						else if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space)
						{
							if (selectedMenuItem == 0) showNameEntry();
							else if (selectedMenuItem == 1) screen = Screen::Instructions;
							else window.close();
						}
						else if (event.key.code == sf::Keyboard::P) showNameEntry();
						else if (event.key.code == sf::Keyboard::I) screen = Screen::Instructions;
						else if (event.key.code == sf::Keyboard::Q) window.close();
					}
				}
			}
			else if (event.type == sf::Event::KeyPressed)
			{
				if (event.key.code == sf::Keyboard::Escape)
				{
					screen = Screen::Menu;
					continue;
				}
				if (event.key.code == sf::Keyboard::Left || event.key.code == sf::Keyboard::A)
				{
					theta -= 45;
					if (theta < -315)
					{
						theta = 0;
					}
				}
				else if (event.key.code == sf::Keyboard::Right || event.key.code == sf::Keyboard::D)
				{
					theta += 45;
					if (theta > 315)
					{
						theta = 0;
					}
				}
				else if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W)
				{
					if (theta == 0)
					{
						y--;
						if (ptr[y][x] == '#')
						{
							y++;
						}
						if (y == 1 && x == 1)
						{
							y = 28;
							x = 29;
						}
						if (x == 16 && y == 6)
						{
							x = 9;
							y = 28;
						}

					}
					else if (theta == 45)
					{
						y--;
						x++;
						if (ptr[y][x] == '#')
						{
							y++;
							x--;
						}
					}
					else if (theta == 90)
					{
						x++;
						if (ptr[y][x] == '#')
						{
							x--;
						}
						if (y == 29 && x == 9)
						{
							y = 6;
							x = 17;
						}
						if (y == 29 && x == 29)
						{
							y = 1;
							x = 2;
						}

					}
					else if (theta == 135)
					{
						y++;
						x++;
						if (ptr[y][x] == '#')
						{
							y--;
							x--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 17;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 2;
						}
					}
					else if (theta == 180)
					{
						y++;
						if (ptr[y][x] == '#')
						{
							y--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 16;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 1;
						}
					}
					else if (theta == 225)
					{
						y++;
						x--;
						if (ptr[y][x] == '#')
						{
							y--;
							x++;
						}
					}
					else if (theta == 270)
					{
						x--;
						if (ptr[y][x] == '#')
						{
							x++;
						}
						if (y == 1 && x == 1)
						{
							y = 29;
							x = 28;
						}
						if (x == 11 && y == 29)
						{
							x = 14;
							y = 6;
						}
						if (x == 16 && y == 6)
						{
							x = 8;
							y = 29;
						}
					}
					else if (theta == 315)
					{
						y--;
						x--;
						if (ptr[y][x] == '#')
						{
							y++;
							x++;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 28;
						}
						if (x == 16 && y == 6)
						{
							x = 8;
							y = 28;
						}
					}
					else if (theta == -45)
					{
						y--;
						x--;
						if (ptr[y][x] == '#')
						{
							y++;
							x++;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 28;
						}
						if (x == 16 && y == 6)
						{
							x = 8;
							y = 28;
						}
					}
					else if (theta == -90)
					{
						x--;
						if (ptr[y][x] == '#')
						{
							x++;
						}
						if (y == 1 && x == 1)
						{
							y = 29;
							x = 28;
						}
						if (x == 16 && y == 6)
						{
							x = 8;
							y = 29;
						}

					}
					else if (theta == -135)
					{
						y++;
						x--;
						if (ptr[y][x] == '#')
						{
							y--;
							x++;
						}
					}
					else if (theta == -180)
					{
						y++;
						if (ptr[y][x] == '#')
						{
							y--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 16;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 1;
						}
					}

					else if (theta == -225)
					{
						y++;
						x++;
						if (ptr[y][x] == '#')
						{
							y--;
							x--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 17;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 2;
						}
					}
					else if (theta == -270)
					{
						x++;
						if (ptr[y][x] == '#')
						{
							x--;
						}
						if (y == 29 && x == 29)
						{
							y = 1;
							x = 2;
						}
						if (y == 29 && x == 9)
						{
							y = 6;
							x = 17;
						}
					}
					else if (theta == -315)
					{
						y--;
						x++;
						if (ptr[y][x] == '#')
						{
							y++;
							x--;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 28;
						}
					}

				}
				else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S)
				{
					if (theta == 0)
					{
						y++;
						if (ptr[y][x] == '#')
						{
							y--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 16;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 1;
						}
					}
					else if (theta == 45)
					{
						y++;
						x--;
						if (ptr[y][x] == '#')
						{
							y--;
							x++;
						}
					}
					else if (theta == 90)
					{
						x--;
						if (ptr[y][x] == '#')
						{
							x++;
						}
						if (y == 1 && x == 1)
						{
							y = 29;
							x = 28;
						}

						if (x == 16 && y == 6)
						{
							x = 8;
							y = 29;
						}
					}
					else if (theta == 135)
					{
						y--;
						x--;
						if (ptr[y][x] == '#')
						{
							y++;
							x++;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 28;
						}
						if (x == 16 && y == 6)
						{
							x = 8;
							y = 28;
						}
					}
					else if (theta == 180)
					{
						y--;
						if (ptr[y][x] == '#')
						{
							y++;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 29;
						}
					}
					else if (theta == 225)
					{
						y--;
						x++;
						if (ptr[y][x] == '#')
						{
							y++;
							x--;
						}
					}
					else if (theta == 270)
					{
						x++;
						if (ptr[y][x] == '#')
						{
							x--;
						}
						if (y == 29 && x == 29)
						{
							y = 1;
							x = 2;
						}
						if (y == 29 && x == 9)
						{
							y = 6;
							x = 17;
						}
					}
					else if (theta == 315)
					{
						y++;
						x++;
						if (ptr[y][x] == '#')
						{
							y--;
							x--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 17;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 2;
						}
					}
					else if (theta == -45)
					{
						y++;
						x++;
						if (ptr[y][x] == '#')
						{
							y--;
							x--;
						}
						if (y == 29 && x == 9)
						{
							y = 7;
							x = 17;
						}
						if (y == 29 && x == 29)
						{
							y = 2;
							x = 2;
						}
					}
					else if (theta == -90)
					{
						x++;
						if (ptr[y][x] == '#')
						{
							x--;
						}
						if (y == 29 && x == 29)
						{
							y = 1;
							x = 2;
						}
						if (y == 29 && x == 9)
						{
							y = 6;
							x = 17;
						}
					}
					else if (theta == -135)
					{
						y--;
						x++;
						if (ptr[y][x] == '#')
						{
							y++;
							x--;
						}
					}
					else if (theta == -180)
					{
						y--;
						if (ptr[y][x] == '#')
						{
							y++;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 29;
						}
					}
					else if (theta == -225)
					{
						y--;
						x--;
						if (ptr[y][x] == '#')
						{
							y++;
							x++;
						}
						if (x == 16 && y == 6)
						{
							x = 8;
							y = 28;
						}
						if (x == 1 && y == 1)
						{
							y = 28;
							x = 28;
						}
					}
					else if (theta == -270)
					{
						x--;
						if (ptr[y][x] == '#')
						{
							x++;
						}
						if (y == 1 && x == 1)
						{
							y = 29;
							x = 28;
						}

						if (x == 16 && y == 6)
						{
							x = 8;
							y = 29;
						}
					}
					else if (theta == -315)
					{
						y++;
						x--;
						if (ptr[y][x] == '#')
						{
							y--;
							x++;
						}

					}
				}

				else if (event.key.code == sf::Keyboard::J)
				{
					player2Theta -= 45;
					if (player2Theta < -315) player2Theta = 0;
				}
				else if (event.key.code == sf::Keyboard::L)
				{
					player2Theta += 45;
					if (player2Theta > 315) player2Theta = 0;
				}
				else if (event.key.code == sf::Keyboard::I)
				{
					moveTank(player2x, player2y, player2Theta, true, x, y);
				}
				else if (event.key.code == sf::Keyboard::K)
				{
					moveTank(player2x, player2y, player2Theta, false, x, y);
				}
				else if (event.key.code == sf::Keyboard::Space)
				{
					int index = free_bullet(1);
					if (index != -1)
					{
						thetaarr[index] = player2Theta;
						bulletx[index] = player2y;
						bullety[index] = player2x;
						bulletLife[index].restart();
						fireSound.play();
					}
					else
					{
						cout << "no bullets";
					}
				}
				else if (event.key.code == sf::Keyboard::F)
				{
					int index = free_bullet(0);
					if (index == -1)
					{
						cout << "no bullets";
					}
					else
					{
						thetaarr[index] = theta;
						bulletx[index] = y;
						bullety[index] = x;
						bulletLife[index].restart();
						fireSound.play();
					}


				}
			}

		}

		// Use a press edge for these buttons, so their action does not depend on
		// a mouse-release event being delivered by the operating system.
		const bool resultsMouseIsDown = sf::Mouse::isButtonPressed(sf::Mouse::Left);
		if (screen == Screen::Results && resultsMouseIsDown && !resultsMouseWasDown)
		{
			const sf::Vector2f mousePosition = window.mapPixelToCoords(sf::Mouse::getPosition(window));
			if (restartButton.contains(mousePosition))
				startMatch();
			else if (resultsQuitButton.contains(mousePosition))
				window.close();
		}
		resultsMouseWasDown = resultsMouseIsDown;

		// Player 1's legacy movement path updates x/y directly, so check its
		// destination after input has been processed.
		if (x == player2x && y == player2y)
		{
			tanksCollided = true;
		}

		if (screen != Screen::Playing)
		{
			window.clear(sf::Color(18, 24, 19));
			window.draw(menuBackground);
			// A subtle wash keeps the menu text readable without obscuring the artwork.
			sf::RectangleShape cinematicOverlay(sf::Vector2f(windowWidth, windowHeight));
			cinematicOverlay.setFillColor(sf::Color(12, 18, 14, 60));
			window.draw(cinematicOverlay);
			/*sf::Text titleGlow("TANK MAZE", menuFont, 64);
			titleGlow.setStyle(sf::Text::Bold);
			titleGlow.setFillColor(sf::Color(35, 231, 255, 90));
			titleGlow.setOutlineColor(sf::Color(35, 231, 255, 125));
			titleGlow.setOutlineThickness(7.f);
			sf::FloatRect titleGlowBounds = titleGlow.getLocalBounds();
			titleGlow.setPosition((868.f - titleGlowBounds.width) / 2.f - titleGlowBounds.left, 150.f);
			window.draw(titleGlow);*/

			/*sf::Text title("TANK MAZE", menuFont, 64);
			title.setStyle(sf::Text::Bold);
			title.setFillColor(sf::Color(238, 253, 255));
			title.setOutlineColor(sf::Color(4, 27, 58));
			title.setOutlineThickness(2.f);
			sf::FloatRect titleBounds = title.getLocalBounds();
			title.setPosition((868.f - titleBounds.width) / 2.f - titleBounds.left, 150.f);
			window.draw(title);*/

			if (screen == Screen::Menu)
			{
				sf::Text subtitle("Navigate the maze. Dodge your own bouncing shells.", menuFont, 20);
				subtitle.setFillColor(sf::Color(222, 218, 195));
				sf::FloatRect subtitleBounds = subtitle.getLocalBounds();
				subtitle.setPosition((868.f - subtitleBounds.width) / 2.f - subtitleBounds.left, 290.0f);
				window.draw(subtitle);
				const sf::Vector2f mousePosition = window.mapPixelToCoords(sf::Mouse::getPosition(window));
				const bool mousePressed = sf::Mouse::isButtonPressed(sf::Mouse::Left);
				drawMenuButton(window, menuFont, playButton, "PLAY", selectedMenuItem == 0,
					playButton.contains(mousePosition), mousePressed && playButton.contains(mousePosition));
				drawMenuButton(window, menuFont, instructionsButton, "INSTRUCTIONS", selectedMenuItem == 1,
					instructionsButton.contains(mousePosition), mousePressed && instructionsButton.contains(mousePosition));
				drawMenuButton(window, menuFont, quitButton, "QUIT", selectedMenuItem == 2,
					quitButton.contains(mousePosition), mousePressed && quitButton.contains(mousePosition));
				sf::Text hint("Mouse: click a button     Keyboard: Up/Down + Enter", menuFont, 17);
				hint.setFillColor(sf::Color(203, 199, 171));
				hint.setPosition(214.f, 710.f);
				window.draw(hint);
			}
			else if (screen == Screen::NameEntry)
			{
				sf::Text title("ENTER PLAYER NAMES", menuFont, 38);
				title.setStyle(sf::Text::Bold);
				title.setFillColor(sf::Color::White);
				title.setPosition(205.f, 270.f);
				window.draw(title);
				sf::Text hint("Type a name, then press Enter to continue", menuFont, 20);
				hint.setFillColor(sf::Color(203, 223, 245));
				hint.setPosition(236.f, 327.f);
				window.draw(hint);
				for (int i = 0; i < 2; ++i)
				{
					const float top = 390.f + i * 125.f;
					const bool active = activeNameField == i;
					drawRoundedRectangle(window, sf::FloatRect(190.f, top, 488.f, 75.f), 16.f,
						active ? sf::Color(40, 230, 255) : sf::Color(54, 82, 120));
					drawRoundedRectangle(window, sf::FloatRect(193.f, top + 3.f, 482.f, 69.f), 14.f, sf::Color(5, 18, 39));
					const string label = i == 0 ? "PLAYER 1" : "PLAYER 2";
					const string& name = i == 0 ? player1Name : player2Name;
					sf::Text field(label + ": " + (name.empty() && active ? "|" : name), menuFont, 26);
					field.setFillColor(i == 0 ? sf::Color(255, 148, 165) : sf::Color(125, 245, 194));
					field.setPosition(216.f, top + 22.f);
					window.draw(field);
				}
				sf::Text controls("Enter: next / start     Tab: switch field     Esc: back", menuFont, 17);
				controls.setFillColor(sf::Color(203, 199, 171));
				controls.setPosition(198.f, 670.f);
				window.draw(controls);
			}
			else if (screen == Screen::Instructions)
			{
				sf::Text instructions(
					"HOW TO PLAY\n\n"
					"Player 1: Arrow keys / W A S D - move and turn, F - fire\n"
					"Player 2: I / J / K / L - move and turn, G - fire\n\n"
					"Shells bounce off maze walls. Avoid being hit by one!\n"
					"Use the glowing portals to jump across the maze.\n\n"
					"Press Escape to return to the menu.", menuFont, 23);
				instructions.setFillColor(sf::Color(239, 233, 209));
				instructions.setPosition(145.f, 300.f);
				window.draw(instructions);
			}
			else
			{
				const string winnerName = player1Wins == player2Wins ? "It's a tie!" :
					(player1Wins > player2Wins ? player1Name : player2Name);
				const string winnerText = player1Wins == player2Wins ? "BOTH PLAYERS FOUGHT BRAVELY" : winnerName + " WINS!";
				sf::Text results("MATCH COMPLETE\n\n" + winnerText +
					"\nCongratulations!\n\nFinal score\n" + player1Name + ": " + to_string(player1Wins) +
					"\n" + player2Name + ": " + to_string(player2Wins), menuFont, 29);
				results.setFillColor(sf::Color(239, 233, 209));
				results.setPosition(300.f, 300.f);
				window.draw(results);
				const sf::Vector2f mousePosition = window.mapPixelToCoords(sf::Mouse::getPosition(window));
				const bool mousePressed = sf::Mouse::isButtonPressed(sf::Mouse::Left);
				drawMenuButton(window, menuFont, restartButton, "RESTART", false,
					restartButton.contains(mousePosition), mousePressed && restartButton.contains(mousePosition));
				drawMenuButton(window, menuFont, resultsQuitButton, "QUIT", false,
					resultsQuitButton.contains(mousePosition), mousePressed && resultsQuitButton.contains(mousePosition));
			}
			window.display();
			continue;
		}

		removeBullets();
		Tanktex.loadFromFile(tankTextureForAngle(theta));
		Tank2tex.loadFromFile(greenTankTextureForAngle(player2Theta));

		const float animationTime = animationClock.getElapsedTime().asSeconds();
		drawGameplayBackground(window, animationTime);
		{
			for (int i = 0;i < size1;i++)
			{
				for (int j = 0;j < size1;j++)
				{
					for (int k = 0;k < bulletCount;k++)
					{
						if (i == bulletx[k] && j == bullety[k])
						{
							if (thetaarr[k] == 0)
							{
								bullet.loadFromFile("bullet.png");
							}
							else if (thetaarr[k] == 45 || thetaarr[k] == -315)
							{

								bullet.loadFromFile("bullet45.png");
							}
							else if (thetaarr[k] == 90 || thetaarr[k] == -270)
							{
								bullet.loadFromFile("bullet90.png");
							}
							else if (thetaarr[k] == 135 || thetaarr[k] == -225)
							{
								bullet.loadFromFile("bullet135.png");
							}
							else if (thetaarr[k] == 180 || thetaarr[k] == -180)
							{
								bullet.loadFromFile("bullet180.png");
							}
							else if (thetaarr[k] == 225 || thetaarr[k] == -135)
							{
								bullet.loadFromFile("bullet225.png");
							}
							else if (thetaarr[k] == 270 || thetaarr[k] == -90)
							{
								bullet.loadFromFile("bullet270.png");
							}
							else if (thetaarr[k] == 315 || thetaarr[k] == -45)
							{
								bullet.loadFromFile("bullet315.png");
							}
							Bullet.setScale(1.0f, 1.0f);
							Bullet.setPosition(j * 28.f, headerHeight + i * 30.f);
							window.draw(Bullet);
						}
					}
					if (ptr[i][j] == '#')
					{
						drawNeonWall(window, j * 28.f, headerHeight + i * 30.f);
					}
					else if (j == x && i == y)
					{
						if (theta == 45 || theta == 225 || theta == 135 || theta == 315 || theta == -45 || theta == -225 || theta == -135 || theta == -315)
						{
							Tank.setScale(1.1f, 1.1f);
						}
						else
						{
							Tank.setScale(1.0f, 1.0f);
						}
						Tank.setPosition(j * 28.f, headerHeight + i * 30.f);
						window.draw(Tank);
					}
					else if (j == player2x && i == player2y)
					{
						if (player2Theta == 45 || player2Theta == 225 || player2Theta == 135 || player2Theta == 315 ||
							player2Theta == -45 || player2Theta == -225 || player2Theta == -135 || player2Theta == -315)
						{
							Tank2.setScale(1.1f, 1.1f);
						}
						else
						{
							Tank2.setScale(1.0f, 1.0f);
						}
						Tank2.setPosition(j * 28.f, headerHeight + i * 30.f);
						window.draw(Tank2);
					}
					else if ((j == 1 && i == 1) || (j == 9 && i == 29) || (j == 29 && i == 29) || (j == 16 && i == 6))
					{
						drawNeonPortal(window, Portal, j * 28.f, headerHeight + i * 30.f, animationTime);

					}
				}

			}
		}
		drawMatchHeader(window, menuFont, player1Name, player2Name, player1Wins, player2Wins);
		// Display the updated frame
		window.display();
		// Advance shells at a fixed interval instead of once per rendered frame.
		// This keeps their speed consistent and deliberately slower than before.
		if (bulletMovementClock.getElapsedTime().asSeconds() >= 0.10f)
		{
			bulletMovementClock.restart();
			bool bulletBounced = false;
			for (int i = 0;i < bulletCount;i++)
			{
			if (thetaarr[i] == 0)
			{
				bulletx[i]--;
			}
			/*else if (thetaarr[i] == 45 || thetaarr[i]==-315)
			{
				bulletx[i]--;
				bullety[i]++;
			}*/
			else if (thetaarr[i] == 45 || thetaarr[i] == -315)
			{
				bulletBounced = moveDiagonalBullet(i, -1, 1) || bulletBounced;
			}
		/*	else if (thetaarr[i] == -45 || thetaarr[i]==315)
			{

				bulletx[i]--;
				bullety[i]--;}

			*/
			else if (thetaarr[i] == -45 || thetaarr[i] == 315)
			{
				bulletBounced = moveDiagonalBullet(i, -1, -1) || bulletBounced;
			}
			else if (thetaarr[i] == 90 || thetaarr[i] == -270)
			{
				bullety[i]++;
			}
			/*else if (thetaarr[i] == 135 || thetaarr[i] == -225)
			{
				bulletx[i]++;
				bullety[i]++;
			}*/
			else if (thetaarr[i] == 135 || thetaarr[i] == -225)
			{
				bulletBounced = moveDiagonalBullet(i, 1, 1) || bulletBounced;
			}
			else if (thetaarr[i] == 180 || thetaarr[i] == -180)
			{
				bulletx[i]++;
			}
		/*	else if (thetaarr[i] == 225 || thetaarr[i] == -135)
			{
				bulletx[i]++;
				bullety[i]--;
			}*/
			else if (thetaarr[i] == 225 || thetaarr[i] == -135)
			{
				bulletBounced = moveDiagonalBullet(i, 1, -1) || bulletBounced;
			}
			else if (thetaarr[i] == 270 || thetaarr[i] == -90)
			{
				bullety[i]--;
			}

			moveBulletThroughPortal(i);
			
			}
			bulletBounced = Reload_bullet() || bulletBounced;
			if (bulletBounced)
			{
				bulletBounceSound.play();
			}
			const bool player1Destroyed = tanksCollided || tankDestroyed(x, y);
			const bool player2Destroyed = tanksCollided || tankDestroyed(player2x, player2y);
			if (player1Destroyed || player2Destroyed)
			{
				cout << "Tank destroyed!" << endl;
				tankExplosionSound.play();
				sf::sleep(sf::milliseconds(700));

				// A collision or simultaneous hit is a drawn round; otherwise the
				// surviving tank earns one round win.
				if (player1Destroyed && !player2Destroyed)
				{
					++player2Wins;
				}
				else if (player2Destroyed && !player1Destroyed)
				{
					++player1Wins;
				}

				// A draw gives neither player a light. Continue until one player has
				// filled all three of their own lights.
				if (player1Wins == winsToFinishMatch || player2Wins == winsToFinishMatch)
				{
					backgroundMusic.stop();
					screen = Screen::Results;
				}
				else
				{
					resetRound();
				}
			}
		}
	}
		return 0;

	
}
