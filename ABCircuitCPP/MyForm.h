#pragma once

namespace TicTacToeCpp {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;
	using namespace System::Drawing::Drawing2D;

	public ref class MyForm : public System::Windows::Forms::Form
	{
	private:
		enum class Screen { Start, Instructions, LevelMenu, Gameplay, Result };
		Screen currentScreen = Screen::Start;
		Image^ startScreenImage;
		Image^ levelMenuImage;
		Image^ instructionsImage;
		Image^ boardImage;
		bool isButtonPressed = false;
		PictureBox^ gameImage;
		Image^ wireImage;
		Image^ cornerWireImage;
		Image^ resistorImage;
		Image^ batteryImage;
		Image^ lightOffImage;
		Image^ lightOnImage;
		int currentLevel = 1;
		Timer^ levelAdvanceTimer;

		Timer^ glowTimer;
		array<int, 2>^ glowDistance;
		int glowStep = -1;
		int glowEndStep = 0;
		bool isGlowAnimating = false;
		bool glowSucceeded = false;
		bool bulbReached = false;

		Image^ oneStarImage;
		Image^ twoStarImage;
		Image^ threeStarImage;
		int lastStarRating = 0;

		int highestUnlockedLevel = 1;

		array<int, 2>^ boardGrid;
		array<int, 2>^ sidebarGrid;

		bool isDragging = false;
		int draggedItemType = 0;
		bool draggedFromBoard = false;
		int dragSourceRow = -1;
		int dragSourceCol = -1;
		System::Drawing::Point currentMousePos;
		System::Drawing::Point mouseDownPos;

	public:
		MyForm(void)
		{
			InitializeComponent();

			String^ imgDir = System::IO::Path::Combine(AppDomain::CurrentDomain->BaseDirectory, L"Images");

			wireImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Wire.png"));
			cornerWireImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Corner_Wire.png"));
			resistorImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Resistor.png"));
			batteryImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Battery.png"));
			lightOffImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Light_Off.png"));
			lightOnImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Light_On.png"));

			ResetBoard();

			sidebarGrid = gcnew array<int, 2>(5, 2);
			sidebarGrid[0, 0] = 1;

			gameImage = gcnew PictureBox();
			startScreenImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Start_Screen_Updated.png"));
			levelMenuImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Level_Screen.png"));
			instructionsImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Updated_Instructions.png"));
			oneStarImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"One_Star.png"));
			twoStarImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Two_Star.png"));
			threeStarImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Three_Star.png"));
			gameImage->Image = startScreenImage;
			gameImage->SizeMode = PictureBoxSizeMode::Zoom;
			gameImage->Dock = DockStyle::Fill;

			gameImage->MouseDown += gcnew MouseEventHandler(this, &MyForm::GameImage_MouseDown);
			gameImage->MouseMove += gcnew MouseEventHandler(this, &MyForm::GameImage_MouseMove);
			gameImage->MouseUp += gcnew MouseEventHandler(this, &MyForm::GameImage_MouseUp);
			gameImage->Paint += gcnew PaintEventHandler(this, &MyForm::GameImage_Paint);

			this->Controls->Add(gameImage);

			levelAdvanceTimer = gcnew Timer(components);
			levelAdvanceTimer->Interval = 1000;
			levelAdvanceTimer->Tick += gcnew EventHandler(this, &MyForm::OnLevelCompleteTimer);

			glowTimer = gcnew Timer(components);
			glowTimer->Interval = 300;
			glowTimer->Tick += gcnew EventHandler(this, &MyForm::OnGlowTick);
		}

		System::Drawing::Rectangle ScaleRect(int imgX, int imgY, int imgW, int imgH)
		{
			double scaleX = (double)gameImage->ClientSize.Width / gameImage->Image->Width;
			double scaleY = (double)gameImage->ClientSize.Height / gameImage->Image->Height;
			double scale = Math::Min(scaleX, scaleY);

			int displayedWidth = (int)(gameImage->Image->Width * scale);
			int displayedHeight = (int)(gameImage->Image->Height * scale);

			int offsetX = (gameImage->ClientSize.Width - displayedWidth) / 2;
			int offsetY = (gameImage->ClientSize.Height - displayedHeight) / 2;

			return System::Drawing::Rectangle(
				offsetX + (int)(imgX * scale),
				offsetY + (int)(imgY * scale),
				(int)(imgW * scale),
				(int)(imgH * scale)
			);
		}

		System::Drawing::Rectangle ScaleReferenceRect(int x, int y, int width, int height)
		{
			double scaleX = gameImage->Image->Width / 2048.0;
			double scaleY = gameImage->Image->Height / 1152.0;
			return ScaleRect(
				(int)(x * scaleX), (int)(y * scaleY),
				(int)(width * scaleX), (int)(height * scaleY));
		}

		System::Drawing::Rectangle GetLevelButtonRect(int level)
		{
			return ScaleReferenceRect(589 + (level - 1) * 341, 657, 196, 197);
		}

		int GetLevelButtonAt(System::Drawing::Point position)
		{
			for (int level = 1; level <= highestUnlockedLevel; level++)
			{
				if (GetLevelButtonRect(level).Contains(position))
					return level;
			}
			return 0;
		}

		void DrawLockedLevel(Graphics^ g, System::Drawing::Rectangle rect)
		{
			g->SmoothingMode = SmoothingMode::AntiAlias;

			SolidBrush^ shade = gcnew SolidBrush(Color::FromArgb(170, 20, 20, 20));
			g->FillRectangle(shade, rect);

			int bodyW = rect.Width * 2 / 5;
			int bodyH = rect.Height / 3;
			int bodyX = rect.Left + (rect.Width - bodyW) / 2;
			int bodyY = rect.Top + rect.Height / 2;

			int shackleW = bodyW * 2 / 3;
			int shackleH = bodyH;
			int shackleX = rect.Left + (rect.Width - shackleW) / 2;
			int shackleY = bodyY - shackleH / 2 - 2;

			float penWidth = Math::Max(2.0f, rect.Width / 18.0f);
			Pen^ shacklePen = gcnew Pen(Color::FromArgb(230, 230, 230), penWidth);
			g->DrawArc(shacklePen, shackleX, shackleY, shackleW, shackleH, 180, 180);
			g->DrawLine(shacklePen, shackleX, shackleY + shackleH / 2, shackleX, bodyY);
			g->DrawLine(shacklePen, shackleX + shackleW, shackleY + shackleH / 2, shackleX + shackleW, bodyY);

			SolidBrush^ bodyBrush = gcnew SolidBrush(Color::FromArgb(230, 230, 230));
			g->FillRectangle(bodyBrush, bodyX, bodyY, bodyW, bodyH);

			delete shade;
			delete shacklePen;
			delete bodyBrush;
		}

		System::Drawing::Rectangle GetStartButtonRect()
		{
			return ScaleReferenceRect(725, 802, 402, 153);
		}

		System::Drawing::Rectangle GetBackButtonRect()
		{
			return ScaleReferenceRect(25, 16, 168, 163);
		}

		bool IsOverBackButton(System::Drawing::Point position)
		{
			System::Drawing::Rectangle bounds = GetBackButtonRect();
			if (bounds.Width <= 0 || bounds.Height <= 0)
				return false;

			double x = 2.0 * (position.X - bounds.Left) / bounds.Width - 1.0;
			double y = 2.0 * (position.Y - bounds.Top) / bounds.Height - 1.0;
			return x * x + y * y <= 1.0;
		}

		void ShowLevelMenu()
		{
			ClearGlow();
			currentScreen = Screen::LevelMenu;
			isButtonPressed = false;
			gameImage->Cursor = Cursors::Default;
			gameImage->Image = levelMenuImage;
			this->Text = L"ABCircuit";
			gameImage->Invalidate();
		}

		void ShowInstructions()
		{
			ClearGlow();
			currentScreen = Screen::Instructions;
			isButtonPressed = false;
			gameImage->Cursor = Cursors::Hand;
			gameImage->Image = instructionsImage;
			this->Text = L"ABCircuit - Instructions";
			gameImage->Invalidate();
		}

		void ShowStartScreen()
		{
			ClearGlow();
			currentScreen = Screen::Start;
			isButtonPressed = false;
			gameImage->Cursor = Cursors::Default;
			gameImage->Image = startScreenImage;
			this->Text = L"ABCircuit";
			gameImage->Invalidate();
		}

		System::Drawing::Rectangle ScaleResultRect(int x, int y, int width, int height)
		{
			double scaleX = gameImage->Image->Width / 2640.0;
			double scaleY = gameImage->Image->Height / 1485.0;
			return ScaleRect(
				(int)(x * scaleX), (int)(y * scaleY),
				(int)(width * scaleX), (int)(height * scaleY));
		}

		System::Drawing::Rectangle GetResultTopButtonRect()
		{
			if (lastStarRating == 3)
				return ScaleResultRect(1122, 1045, 362, 110);
			return ScaleResultRect(1078, 1045, 450, 110);
		}

		System::Drawing::Rectangle GetResultHomeButtonRect()
		{
			return ScaleResultRect(1122, 1210, 362, 110);
		}

		int GetResultButtonAt(System::Drawing::Point position)
		{
			if (GetResultTopButtonRect().Contains(position)) return 1;
			if (GetResultHomeButtonRect().Contains(position)) return 2;
			return 0;
		}

		int GetStarRating(int level, int score)
		{
			int perfectLimit = (level == 1) ? 5 : ((level == 2) ? 11 : 10);
			int mostlyLimit = (level == 1) ? 24 : ((level == 2) ? 22 : 18);

			if (score <= perfectLimit) return 3;
			if (score <= mostlyLimit) return 2;
			return 1;
		}

		int CalculateScore(array<bool, 2>^ visited)
		{
			int total = 0;
			for (int r = 0; r < 7; r++)
			{
				for (int c = 0; c < 7; c++)
				{
					int itemType = boardGrid[r, c];
					if (visited[r, c] && (itemType == 1 || itemType == 3))
						total += GetCellOptimizationValue(r, c);
				}
			}
			return total;
		}

		void ShowResultScreen(int stars)
		{
			ClearGlow();
			lastStarRating = stars;

			if (stars == 3 && currentLevel < 3 && currentLevel + 1 > highestUnlockedLevel)
				highestUnlockedLevel = currentLevel + 1;
			currentScreen = Screen::Result;
			isButtonPressed = false;
			isDragging = false;
			gameImage->Cursor = Cursors::Default;

			if (stars == 3)
				gameImage->Image = threeStarImage;
			else if (stars == 2)
				gameImage->Image = twoStarImage;
			else
				gameImage->Image = oneStarImage;

			this->Text = String::Format(L"ABCircuit - Level {0} Complete", currentLevel);
			gameImage->Invalidate();
		}

		void DrawButtonHover(Graphics^ g, System::Drawing::Rectangle rect)
		{
			if (rect.Contains(currentMousePos))
			{
				System::Drawing::Rectangle drawRect = rect;
				int alpha = 55;
				if (isButtonPressed && rect.Contains(mouseDownPos))
				{
					drawRect.Offset(3, 4);
					alpha = 110;
				}

				SolidBrush^ glow = gcnew SolidBrush(Color::FromArgb(alpha, 0, 255, 180));
				Pen^ border = gcnew Pen(Color::FromArgb(230, 0, 255, 180), 3.0f);
				g->FillRectangle(glow, drawRect);
				g->DrawRectangle(border, drawRect);
				delete glow;
				delete border;
			}
		}

		static const char* GetPixelGlyph(wchar_t ch)
		{
			switch (ch)
			{
			case L'A': return ".###.#...##...#######...##...##...#";
			case L'B': return "####.#...##...#####.#...##...#####.";
			case L'C': return ".###.#...##....#....#....#...#.###.";
			case L'D': return "####.#...##...##...##...##...#####.";
			case L'E': return "######....#....####.#....#....#####";
			case L'F': return "######....#....####.#....#....#....";
			case L'G': return ".###.#...##....#.####...##...#.###.";
			case L'H': return "#...##...##...#######...##...##...#";
			case L'I': return ".###...#....#....#....#....#...###.";
			case L'J': return "..###...#....#....#....#.#..#..##..";
			case L'K': return "#...##..#.#.#..##...#.#..#..#.#...#";
			case L'L': return "#....#....#....#....#....#....#####";
			case L'M': return "#...###.###.#.##.#.##...##...##...#";
			case L'N': return "#...##...###..##.#.##..###...##...#";
			case L'O': return ".###.#...##...##...##...##...#.###.";
			case L'P': return "####.#...##...#####.#....#....#....";
			case L'Q': return ".###.#...##...##...##.#.##..#..##.#";
			case L'R': return "####.#...##...#####.#.#..#..#.#...#";
			case L'S': return ".#####....#.....###.....#....#####.";
			case L'T': return "#####..#....#....#....#....#....#..";
			case L'U': return "#...##...##...##...##...##...#.###.";
			case L'V': return "#...##...##...##...##...#.#.#...#..";
			case L'W': return "#...##...##...##.#.##.#.##.#.#.#.#.";
			case L'X': return "#...##...#.#.#...#...#.#.#...##...#";
			case L'Y': return "#...##...#.#.#...#....#....#....#..";
			case L'Z': return "#####....#...#...#...#...#....#####";
			case L'0': return ".###.#...##..###.#.###..##...#.###.";
			case L'1': return "..#...##....#....#....#....#...###.";
			case L'2': return ".###.#...#....#...#...#...#...#####";
			case L'3': return "#####...#...#.....#.....##...#.###.";
			case L'4': return "...#...##..#.#.#..#.#####...#....#.";
			case L'5': return "######....####.....#....##...#.###.";
			case L'6': return "..##..#...#....####.#...##...#.###.";
			case L'7': return "#####....#...#...#...#....#....#...";
			case L'8': return ".###.#...##...#.###.#...##...#.###.";
			case L'9': return ".###.#...##...#.####....#...#..##..";
			case L' ': return "...................................";
			case L'.': return "..........................##...##..";
			case L',': return ".....................##....#...#...";
			case L':': return "......##...##........##...##.......";
			case L'/': return ".........#...#...#...#...#.........";
			case L'=': return "..........#####.....#####..........";
			case L'-': return "...............#####...............";
			case L'>': return ".#.....#.....#.....#...#...#...#...";
			case L'(': return "...#...#...#....#....#.....#.....#.";
			case L')': return ".#.....#.....#....#....#...#...#...";
			case L'!': return "..#....#....#....#....#.........#..";
			case L'\u03A9': return ".###.#...##...##...#.#.#..#.#.##.##";
			default: return nullptr;
			}
		}

		void DrawPixelText(Graphics^ g, String^ text, RectangleF box, Brush^ brush)
		{
			array<String^>^ lines = text->ToUpperInvariant()->Split(L'\n');
			int maxChars = 1;
			for each(String ^ line in lines)
				maxChars = Math::Max(maxChars, line->Length);

			int unitsWide = maxChars * 6 - 1;
			int unitsHigh = lines->Length * 9 - 2;
			double fit = Math::Min(box.Width * 0.92 / unitsWide, box.Height * 0.75 / unitsHigh);
			int px = Math::Max(1, (int)Math::Floor(fit));

			SmoothingMode oldSmoothing = g->SmoothingMode;
			g->SmoothingMode = SmoothingMode::None;

			int top = (int)(box.Top + (box.Height - unitsHigh * px) / 2.0f);
			for (int li = 0; li < lines->Length; li++)
			{
				String^ line = lines[li];
				int lineWidth = line->Length * 6 * px - px;
				int left = (int)(box.Left + (box.Width - lineWidth) / 2.0f);
				int y0 = top + li * 9 * px;

				for (int ci = 0; ci < line->Length; ci++)
				{
					const char* glyph = GetPixelGlyph(line[ci]);
					if (glyph == nullptr)
						continue;

					int x0 = left + ci * 6 * px;
					for (int gy = 0; gy < 7; gy++)
						for (int gx = 0; gx < 5; gx++)
							if (glyph[gy * 5 + gx] == '#')
								g->FillRectangle(brush, x0 + gx * px, y0 + gy * px, px, px);
				}
			}

			g->SmoothingMode = oldSmoothing;
		}

		void DrawScorePillBox(Graphics^ g, RectangleF rect, Color fillColor, Color borderColor)
		{
			g->SmoothingMode = SmoothingMode::AntiAlias;
			float radius = Math::Min(rect.Width, rect.Height) * 0.35f;
			GraphicsPath^ path = gcnew GraphicsPath();
			path->AddArc(rect.X, rect.Y, radius, radius, 180, 90);
			path->AddArc(rect.Right - radius, rect.Y, radius, radius, 270, 90);
			path->AddArc(rect.Right - radius, rect.Bottom - radius, radius, radius, 0, 90);
			path->AddArc(rect.X, rect.Bottom - radius, radius, radius, 90, 90);
			path->CloseFigure();

			SolidBrush^ fillBrush = gcnew SolidBrush(fillColor);
			Pen^ borderPen = gcnew Pen(borderColor, 3.0f);
			g->FillPath(fillBrush, path);
			g->DrawPath(borderPen, path);

			delete fillBrush;
			delete borderPen;
			delete path;
		}

		literal int LEVEL3_BATTERY_VOLTS = 12;
		literal int LEVEL3_BULB_MILLIAMPS = 100;

		int GetLevel3TargetOhms()
		{
			return LEVEL3_BATTERY_VOLTS * 1000 / LEVEL3_BULB_MILLIAMPS;
		}

		int GetLevel3ResistorOhms(int row, int col)
		{
			if (currentLevel != 3)
				return 0;

			if (row == 2 && col == 1) return 30;
			if (row == 6 && col == 1) return 50;
			if (row == 0 && col == 3) return 60;
			if (row == 5 && col == 3) return 40;
			if (row == 1 && col == 5) return 20;
			if (row == 6 && col == 5) return 50;

			return 0;
		}

		bool IsFixedLevel3Resistor(int row, int col)
		{
			return GetLevel3ResistorOhms(row, col) > 0;
		}

		int CalculateLevel3Resistance(array<bool, 2>^ visited)
		{
			int total = 0;
			for (int r = 0; r < 7; r++)
				for (int c = 0; c < 7; c++)
					if (visited[r, c] && boardGrid[r, c] == 3)
						total += GetLevel3ResistorOhms(r, c);
			return total;
		}

		void ResetBoard()
		{
			boardGrid = gcnew array<int, 2>(7, 7);
			boardGrid[3, 0] = 4;
			boardGrid[3, 6] = 5;

			if (currentLevel == 3)
			{
				boardGrid[2, 1] = 3;
				boardGrid[6, 1] = 3;
				boardGrid[0, 3] = 3;
				boardGrid[5, 3] = 3;
				boardGrid[1, 5] = 3;
				boardGrid[6, 5] = 3;
			}
		}

		bool IsBlocked(int row, int col)
		{
			if (currentLevel == 1)
				return false;

			switch (col)
			{
			case 1: return row != 2 && row != 6;
			case 3: return row == 1 || row == 2 || row == 3 || row == 6 ||
				(currentLevel == 3 && row == 4);
			case 5: return row != 1 && row != 6;
			default: return false;
			}
		}

		int GetCellOptimizationValue(int row, int col)
		{
			if (currentLevel == 1)
			{
				return Math::Abs(row - 3) + 1;
			}

			if (currentLevel == 2)
			{
				static const int level2Weights[7][7] = {
					{ 3, 0, 1, 1, 1, 0, 2 },
					{ 2, 0, 1, 0, 1, 1, 1 },
					{ 1, 1, 1, 0, 2, 0, 1 },
					{ 0, 0, 2, 0, 2, 0, 0 },
					{ 2, 0, 2, 2, 2, 0, 2 },
					{ 2, 0, 2, 2, 2, 0, 2 },
					{ 2, 2, 2, 0, 2, 2, 2 }
				};

				if (row >= 0 && row < 7 && col >= 0 && col < 7)
					return level2Weights[row][col];
				return 0;
			}

			static const int level3Weights[7][7] = {
				{ 3, 0, 2, 0, 2, 0, 4 },
				{ 2, 0, 2, 0, 2, 0, 4 },
				{ 1, 0, 1, 0, 2, 0, 4 },
				{ 0, 0, 1, 0, 2, 0, 0 },
				{ 4, 0, 1, 0, 1, 0, 1 },
				{ 4, 0, 1, 0, 1, 0, 1 },
				{ 4, 0, 4, 0, 1, 0, 1 }
			};

			if (row >= 0 && row < 7 && col >= 0 && col < 7)
				return level3Weights[row][col];

			return 0;
		}

		bool IsCircuitAccepted(array<bool, 2>^ visited)
		{
			if (!CheckCircuit(visited))
				return false;

			if (currentLevel == 3)
			{
				return CalculateLevel3Resistance(visited) == GetLevel3TargetOhms();
			}

			return true;
		}

		System::Drawing::Rectangle GetPlayButtonRect()
		{
			return ScaleReferenceRect(1560, 905, 290, 135);
		}

		bool IsBoardLocked()
		{
			return isGlowAnimating || levelAdvanceTimer->Enabled;
		}

		void ClearGlow()
		{
			glowTimer->Stop();
			levelAdvanceTimer->Stop();
			isGlowAnimating = false;
			glowSucceeded = false;
			bulbReached = false;
			glowStep = -1;
		}

		void StartCircuitTest()
		{
			if (IsBoardLocked())
				return;

			glowDistance = gcnew array<int, 2>(7, 7);
			for (int r = 0; r < 7; r++)
				for (int c = 0; c < 7; c++)
					glowDistance[r, c] = -1;

			System::Collections::Generic::Queue<System::Drawing::Point>^ queue =
				gcnew System::Collections::Generic::Queue<System::Drawing::Point>();
			for (int r = 0; r < 7; r++)
			{
				for (int c = 0; c < 7; c++)
				{
					if (boardGrid[r, c] == 4)
					{
						glowDistance[r, c] = 0;
						queue->Enqueue(System::Drawing::Point(c, r));
					}
				}
			}

			int bulbDistance = -1;
			int maxDistance = 0;
			int dRow[4] = { 0, 0, -1, 1 };
			int dCol[4] = { -1, 1, 0, 0 };

			while (queue->Count > 0)
			{
				System::Drawing::Point pt = queue->Dequeue();
				int r = pt.Y;
				int c = pt.X;
				int d = glowDistance[r, c];
				if (d > maxDistance)
					maxDistance = d;
				if (boardGrid[r, c] == 5 && bulbDistance < 0)
					bulbDistance = d;

				for (int i = 0; i < 4; i++)
				{
					int nr = r + dRow[i];
					int nc = c + dCol[i];
					if (IsConductive(nr, nc) && glowDistance[nr, nc] < 0)
					{
						glowDistance[nr, nc] = d + 1;
						queue->Enqueue(System::Drawing::Point(nc, nr));
					}
				}
			}

			array<bool, 2>^ visited = gcnew array<bool, 2>(7, 7);
			glowSucceeded = IsCircuitAccepted(visited);

			glowEndStep = (bulbDistance >= 0) ? bulbDistance : maxDistance;
			glowStep = 0;
			bulbReached = false;
			isGlowAnimating = true;

			if (glowEndStep == 0)
				FinishGlow();
			else
				glowTimer->Start();

			gameImage->Invalidate();
		}

		void OnGlowTick(Object^ sender, EventArgs^ e)
		{
			glowStep++;
			if (glowStep >= glowEndStep)
				FinishGlow();
			gameImage->Invalidate();
		}

		void FinishGlow()
		{
			glowTimer->Stop();
			isGlowAnimating = false;
			glowStep = glowEndStep;

			if (glowSucceeded)
			{
				bulbReached = true;
				levelAdvanceTimer->Start();
			}
		}

		void OnLevelCompleteTimer(Object^ sender, EventArgs^ e)
		{
			levelAdvanceTimer->Stop();
			array<bool, 2>^ visited = gcnew array<bool, 2>(7, 7);
			if (currentScreen != Screen::Gameplay || !IsCircuitAccepted(visited))
				return;

			int score = CalculateScore(visited);
			ShowResultScreen(GetStarRating(currentLevel, score));
		}

		void OpenLevel(int level)
		{
			String^ fileName;
			if (level == 1)
				fileName = L"Level_1.png";
			else if (level == 2)
				fileName = L"Level_2.png";
			else
				fileName = L"Level_3.png";
			String^ levelPath = System::IO::Path::Combine(
				AppDomain::CurrentDomain->BaseDirectory, L"Images", fileName);
			Image^ nextBoard = Image::FromFile(levelPath);
			Image^ previousBoard = boardImage;

			currentLevel = level;
			currentScreen = Screen::Gameplay;
			isButtonPressed = false;
			gameImage->Cursor = Cursors::Default;
			isDragging = false;
			draggedFromBoard = false;
			draggedItemType = 0;
			dragSourceRow = -1;
			dragSourceCol = -1;
			ClearGlow();
			ResetBoard();
			boardImage = nextBoard;
			gameImage->Image = boardImage;
			delete previousBoard;
			this->Text = String::Format(L"ABCircuit - Level {0}", currentLevel);
			gameImage->Invalidate();
		}

		void GetLayoutBounds(
			[System::Runtime::InteropServices::Out] System::Drawing::Rectangle% boardRect,
			[System::Runtime::InteropServices::Out] System::Drawing::Rectangle% sideRect,
			[System::Runtime::InteropServices::Out] System::Drawing::Rectangle% trashRect)
		{
			boardRect = ScaleReferenceRect(563, 120, 896, 896);
			sideRect = ScaleReferenceRect(213, 248, 256, 640);
			trashRect = ScaleReferenceRect(1553, 134, 155, 159);
		}

		Image^ GetComponentImage(int type, bool circuitAccepted)
		{
			switch (type)
			{
			case 1: return wireImage;
			case 3: return resistorImage;
			case 4: return batteryImage;
			case 5: return circuitAccepted ? lightOnImage : lightOffImage;
			default: return nullptr;
			}
		}

		void GameImage_MouseDown(Object^ sender, MouseEventArgs^ e)
		{
			if (e->Button != System::Windows::Forms::MouseButtons::Left)
				return;

			if (currentScreen != Screen::Gameplay)
			{
				currentMousePos = e->Location;
				mouseDownPos = e->Location;
				if (currentScreen == Screen::Start)
					isButtonPressed = GetStartButtonRect().Contains(e->Location);
				else if (currentScreen == Screen::Instructions)
					isButtonPressed = true;
				else if (currentScreen == Screen::LevelMenu)
					isButtonPressed = GetLevelButtonAt(e->Location) != 0;
				else
					isButtonPressed = GetResultButtonAt(e->Location) != 0;
				gameImage->Invalidate();
				return;
			}

			System::Drawing::Rectangle boardRect, sideRect, trashRect;
			GetLayoutBounds(boardRect, sideRect, trashRect);

			mouseDownPos = e->Location;
			currentMousePos = e->Location;

			if (IsBoardLocked() || GetPlayButtonRect().Contains(e->Location))
				return;

			if (sideRect.Contains(e->Location))
			{
				int sCol = (e->X - sideRect.Left) * 2 / sideRect.Width;
				int sRow = (e->Y - sideRect.Top) * 5 / sideRect.Height;

				if (sRow >= 0 && sRow < 5 && sCol >= 0 && sCol < 2)
				{
					int itemType = sidebarGrid[sRow, sCol];
					if (itemType != 0)
					{
						isDragging = true;
						draggedItemType = itemType;
						draggedFromBoard = false;
						dragSourceRow = -1;
						dragSourceCol = -1;
						gameImage->Invalidate();
					}
				}
				return;
			}

			if (boardRect.Contains(e->Location))
			{
				int col = (e->X - boardRect.Left) * 7 / boardRect.Width;
				int row = (e->Y - boardRect.Top) * 7 / boardRect.Height;

				if (row >= 0 && row < 7 && col >= 0 && col < 7 &&
					boardGrid[row, col] != 0 && !IsFixedLevel3Resistor(row, col))
				{
					isDragging = true;
					draggedItemType = boardGrid[row, col];
					draggedFromBoard = true;
					dragSourceRow = row;
					dragSourceCol = col;
					gameImage->Invalidate();
				}
			}
		}

		void GameImage_MouseMove(Object^ sender, MouseEventArgs^ e)
		{
			if (currentScreen != Screen::Gameplay)
			{
				currentMousePos = e->Location;
				bool overButton;
				if (currentScreen == Screen::Start)
					overButton = GetStartButtonRect().Contains(e->Location);
				else if (currentScreen == Screen::Instructions)
					overButton = true;
				else if (currentScreen == Screen::LevelMenu)
					overButton = GetLevelButtonAt(e->Location) != 0;
				else
					overButton = GetResultButtonAt(e->Location) != 0;
				gameImage->Cursor = overButton ? Cursors::Hand : Cursors::Default;
				gameImage->Invalidate();
				return;
			}

			bool overPlay = !IsBoardLocked() && GetPlayButtonRect().Contains(e->Location);
			gameImage->Cursor = !isDragging && (IsOverBackButton(e->Location) || overPlay)
				? Cursors::Hand : Cursors::Default;

			if (isDragging)
			{
				currentMousePos = e->Location;
				gameImage->Invalidate();
			}
		}

		void GameImage_MouseUp(Object^ sender, MouseEventArgs^ e)
		{
			if (e->Button != System::Windows::Forms::MouseButtons::Left)
				return;

			if (currentScreen != Screen::Gameplay)
			{
				currentMousePos = e->Location;
				bool pressed = isButtonPressed;
				isButtonPressed = false;

				if (pressed && currentScreen == Screen::Start &&
					GetStartButtonRect().Contains(e->Location))
				{
					ShowInstructions();
				}
				else if (pressed && currentScreen == Screen::Instructions)
				{
					ShowLevelMenu();
					return;
				}
				else if (pressed && currentScreen == Screen::LevelMenu)
				{
					int selectedLevel = GetLevelButtonAt(e->Location);
					if (selectedLevel != 0 && selectedLevel == GetLevelButtonAt(mouseDownPos))
						OpenLevel(selectedLevel);
				}
				else if (pressed && currentScreen == Screen::Result)
				{
					int button = GetResultButtonAt(e->Location);
					if (button != 0 && button == GetResultButtonAt(mouseDownPos))
					{
						if (button == 2)
						{
							ShowStartScreen();
							return;
						}

						if (lastStarRating == 3)
						{
							if (currentLevel < 3)
								OpenLevel(currentLevel + 1);
							else
								ShowLevelMenu();
						}
						else
						{
							OpenLevel(currentLevel);
						}
						return;
					}
				}
				gameImage->Invalidate();
				return;
			}

			if (IsOverBackButton(mouseDownPos) && IsOverBackButton(e->Location))
			{
				ShowLevelMenu();
				return;
			}

			if (IsBoardLocked())
				return;

			if (!isDragging && GetPlayButtonRect().Contains(mouseDownPos) &&
				GetPlayButtonRect().Contains(e->Location))
			{
				StartCircuitTest();
				return;
			}

			System::Drawing::Rectangle boardRect, sideRect, trashRect;
			GetLayoutBounds(boardRect, sideRect, trashRect);

			int moveDist = Math::Abs(e->X - mouseDownPos.X) + Math::Abs(e->Y - mouseDownPos.Y);
			bool wasClick = (moveDist < 6);

			if (wasClick)
			{
				isDragging = false;
				draggedFromBoard = false;

				if (trashRect.Contains(e->Location))
				{
					ClearGlow();
					ResetBoard();
					gameImage->Invalidate();
					return;
				}

				gameImage->Invalidate();
				return;
			}

			if (isDragging)
			{
				if (boardRect.Contains(e->Location))
				{
					int targetCol = (e->X - boardRect.Left) * 7 / boardRect.Width;
					int targetRow = (e->Y - boardRect.Top) * 7 / boardRect.Height;

					if (targetRow >= 0 && targetRow < 7 && targetCol >= 0 && targetCol < 7 &&
						!IsBlocked(targetRow, targetCol) && !IsFixedLevel3Resistor(targetRow, targetCol) &&
						(boardGrid[targetRow, targetCol] == 0 ||
							(draggedFromBoard && targetRow == dragSourceRow && targetCol == dragSourceCol)))
					{
						if (draggedFromBoard && dragSourceRow >= 0 && dragSourceCol >= 0)
						{
							boardGrid[dragSourceRow, dragSourceCol] = 0;
						}

						if (draggedItemType == 4 || draggedItemType == 5)
						{
							for (int r = 0; r < 7; r++)
							{
								for (int c = 0; c < 7; c++)
								{
									if (boardGrid[r, c] == draggedItemType)
										boardGrid[r, c] = 0;
								}
							}
						}

						boardGrid[targetRow, targetCol] = draggedItemType;
					}
				}
				else if (trashRect.Contains(e->Location) || !boardRect.Contains(e->Location))
				{
					if (draggedFromBoard && dragSourceRow >= 0 && dragSourceCol >= 0)
					{
						if ((draggedItemType == 1 || draggedItemType == 3) &&
							!IsFixedLevel3Resistor(dragSourceRow, dragSourceCol))
						{
							boardGrid[dragSourceRow, dragSourceCol] = 0;
						}
					}
				}

				isDragging = false;
				draggedItemType = 0;
				draggedFromBoard = false;
				dragSourceRow = -1;
				dragSourceCol = -1;
				gameImage->Invalidate();
				ClearGlow();
			}
		}

		bool IsConductive(int row, int col)
		{
			if (row < 0 || row >= 7 || col < 0 || col >= 7)
				return false;
			return !IsBlocked(row, col) && boardGrid[row, col] != 0;
		}

		bool CheckCircuit(array<bool, 2>^ visited)
		{
			bool circuitComplete = false;
			System::Collections::Generic::Queue<System::Drawing::Point>^ bfsQueue =
				gcnew System::Collections::Generic::Queue<System::Drawing::Point>();

			for (int r = 0; r < 7; r++)
			{
				for (int c = 0; c < 7; c++)
				{
					if (boardGrid[r, c] == 4)
					{
						bfsQueue->Enqueue(System::Drawing::Point(c, r));
						visited[r, c] = true;
					}
				}
			}

			while (bfsQueue->Count > 0)
			{
				System::Drawing::Point pt = bfsQueue->Dequeue();
				int r = pt.Y;
				int c = pt.X;

				if (boardGrid[r, c] == 5)
				{
					circuitComplete = true;
				}

				int dRow[4] = { 0, 0, -1, 1 };
				int dCol[4] = { -1, 1, 0, 0 };

				for (int i = 0; i < 4; i++)
				{
					int nr = r + dRow[i];
					int nc = c + dCol[i];

					if (nr >= 0 && nr < 7 && nc >= 0 && nc < 7 &&
						IsConductive(nr, nc) && !visited[nr, nc])
					{
						visited[nr, nc] = true;
						bfsQueue->Enqueue(System::Drawing::Point(nc, nr));
					}
				}
			}
			return circuitComplete;
		}

		void GameImage_Paint(Object^ sender, PaintEventArgs^ e)
		{
			if (currentScreen != Screen::Gameplay)
			{
				if (currentScreen == Screen::Start)
					DrawButtonHover(e->Graphics, GetStartButtonRect());
				else if (currentScreen == Screen::Instructions)
				{
				}
				else if (currentScreen == Screen::LevelMenu)
				{
					for (int level = 1; level <= 3; level++)
					{
						if (level <= highestUnlockedLevel)
							DrawButtonHover(e->Graphics, GetLevelButtonRect(level));
						else
							DrawLockedLevel(e->Graphics, GetLevelButtonRect(level));
					}
				}
				else
				{
					DrawButtonHover(e->Graphics, GetResultTopButtonRect());
					DrawButtonHover(e->Graphics, GetResultHomeButtonRect());
				}
				return;
			}

			System::Drawing::Rectangle boardRect, sideRect, trashRect;
			GetLayoutBounds(boardRect, sideRect, trashRect);

			double cellWidth = (double)boardRect.Width / 7.0;
			double cellHeight = (double)boardRect.Height / 7.0;

			double sideCellW = (double)sideRect.Width / 2.0;
			double sideCellH = (double)sideRect.Height / 5.0;
			int sideIconW = (int)(sideCellW * 0.65);
			int sideIconH = (int)(sideCellH * 0.65);

			for (int r = 0; r < 5; r++)
			{
				for (int c = 0; c < 2; c++)
				{
					int itemType = sidebarGrid[r, c];
					if (itemType != 0)
					{
						Image^ img = GetComponentImage(itemType, false);
						if (img != nullptr)
						{
							int ix = (int)(sideRect.Left + c * sideCellW + (sideCellW - sideIconW) / 2);
							int iy = (int)(sideRect.Top + r * sideCellH + (sideCellH - sideIconH) / 2);
							e->Graphics->DrawImage(img, ix, iy, sideIconW, sideIconH);
						}
					}
				}
			}

			array<bool, 2>^ visited = gcnew array<bool, 2>(7, 7);
			bool pathConnected = CheckCircuit(visited);
			int totalOhms = (currentLevel == 3) ? CalculateLevel3Resistance(visited) : 0;
			bool circuitAccepted = pathConnected &&
				(currentLevel != 3 || totalOhms == GetLevel3TargetOhms());

			if (currentLevel == 3)
			{
				System::Drawing::Rectangle hudBounds = ScaleReferenceRect(540, 18, 940, 86);
				RectangleF hudRect((float)hudBounds.X, (float)hudBounds.Y, (float)hudBounds.Width, (float)hudBounds.Height);
				DrawScorePillBox(e->Graphics, hudRect, Color::FromArgb(242, 246, 255), Color::FromArgb(30, 64, 175));

				String^ statusTag;
				if (totalOhms == 0)
					statusTag = L"Your resistors: 0\u03A9 (no resistance = too much current!)";
				else
					statusTag = String::Format(L"Your resistors: {0}\u03A9  ->  {1:F2}A",
						totalOhms, (double)LEVEL3_BATTERY_VOLTS / totalOhms);

				String^ instructionText = String::Format(
					L"Battery {0}V, bulb needs {1:F1}A.  R = V / I = {2}\u03A9\n{3}",
					LEVEL3_BATTERY_VOLTS, LEVEL3_BULB_MILLIAMPS / 1000.0, GetLevel3TargetOhms(), statusTag);

				Brush^ hudTextBrush = circuitAccepted ? Brushes::DarkGreen : Brushes::MidnightBlue;
				DrawPixelText(e->Graphics, instructionText, hudRect, hudTextBrush);
			}

			int markerWidth = (int)(cellWidth * 0.65);
			int markerHeight = (int)(cellHeight * 0.65);

			if (glowStep >= 0 && glowDistance != nullptr)
			{
				SolidBrush^ glowFill = gcnew SolidBrush(Color::FromArgb(110, 255, 230, 70));
				Pen^ glowEdge = gcnew Pen(Color::FromArgb(200, 255, 200, 0), 2.0f);
				SmoothingMode oldSmoothing = e->Graphics->SmoothingMode;
				e->Graphics->SmoothingMode = SmoothingMode::None;

				double side = Math::Min(cellWidth, cellHeight) * 0.9;
				for (int row = 0; row < 7; row++)
				{
					for (int column = 0; column < 7; column++)
					{
						int d = glowDistance[row, column];
						if (d < 0 || d > glowStep || boardGrid[row, column] == 0)
							continue;

						int gx = (int)(boardRect.Left + column * cellWidth + (cellWidth - side) / 2.0);
						int gy = (int)(boardRect.Top + row * cellHeight + (cellHeight - side) / 2.0);
						int gs = (int)side;
						e->Graphics->FillRectangle(glowFill, gx, gy, gs, gs);
						e->Graphics->DrawRectangle(glowEdge, gx, gy, gs, gs);
					}
				}
				e->Graphics->SmoothingMode = oldSmoothing;
				delete glowFill;
				delete glowEdge;
			}

			for (int row = 0; row < 7; row++)
			{
				for (int column = 0; column < 7; column++)
				{
					if (isDragging && draggedFromBoard &&
						row == dragSourceRow && column == dragSourceCol)
						continue;

					int itemType = boardGrid[row, column];
					if (itemType == 0)
						continue;

					int x = (int)(boardRect.Left + column * cellWidth + (cellWidth - markerWidth) / 2);
					int y = (int)(boardRect.Top + row * cellHeight + (cellHeight - markerHeight) / 2);

					if (itemType == 1)
					{
						bool up = IsConductive(row - 1, column);
						bool down = IsConductive(row + 1, column);
						bool left = IsConductive(row, column - 1);
						bool right = IsConductive(row, column + 1);

						bool isCorner =
							(up && left && !down && !right) ||
							(up && right && !down && !left) ||
							(down && left && !up && !right) ||
							(down && right && !up && !left);

						bool isVertical = (up || down) && !left && !right;

						if (isCorner)
						{
							Image^ rotatedCorner = safe_cast<Image^>(cornerWireImage->Clone());
							if (up && right)
								rotatedCorner->RotateFlip(RotateFlipType::Rotate90FlipNone);
							else if (down && right)
								rotatedCorner->RotateFlip(RotateFlipType::Rotate180FlipNone);
							else if (down && left)
								rotatedCorner->RotateFlip(RotateFlipType::Rotate270FlipNone);

							e->Graphics->DrawImage(rotatedCorner, x, y, markerWidth, markerHeight);
							delete rotatedCorner;
						}
						else if (isVertical)
						{
							Image^ rotatedWire = safe_cast<Image^>(wireImage->Clone());
							rotatedWire->RotateFlip(RotateFlipType::Rotate90FlipNone);
							e->Graphics->DrawImage(rotatedWire, x, y, markerWidth, markerHeight);
							delete rotatedWire;
						}
						else
						{
							e->Graphics->DrawImage(wireImage, x, y, markerWidth, markerHeight);
						}
					}
					else
					{
						Image^ img = GetComponentImage(itemType, bulbReached);
						if (img != nullptr)
						{
							e->Graphics->DrawImage(img, x, y, markerWidth, markerHeight);
						}

						int ohms = GetLevel3ResistorOhms(row, column);
						if (itemType == 3 && ohms > 0)
						{
							float badgeW = (float)(cellWidth * 0.62);
							float badgeH = (float)(cellHeight * 0.28);
							RectangleF badgeRect(
								(float)(boardRect.Left + column * cellWidth + (cellWidth - badgeW) / 2.0),
								(float)(boardRect.Top + (row + 1) * cellHeight - badgeH - cellHeight * 0.04),
								badgeW,
								badgeH
							);

							Color badgeFill = visited[row, column]
								? Color::FromArgb(220, 252, 231)
								: Color::FromArgb(254, 243, 199);
							Color badgeBorder = visited[row, column]
								? Color::FromArgb(22, 163, 74)
								: Color::FromArgb(180, 83, 9);

							DrawScorePillBox(e->Graphics, badgeRect, badgeFill, badgeBorder);

							String^ badgeText = String::Format(L"{0}\u03A9", ohms);
							DrawPixelText(e->Graphics, badgeText, badgeRect, Brushes::Black);
						}
					}
				}
			}

			if (isDragging && draggedItemType != 0)
			{
				if (boardRect.Contains(currentMousePos))
				{
					int hoverCol = (currentMousePos.X - boardRect.Left) * 7 / boardRect.Width;
					int hoverRow = (currentMousePos.Y - boardRect.Top) * 7 / boardRect.Height;

					int hx = (int)(boardRect.Left + hoverCol * cellWidth);
					int hy = (int)(boardRect.Top + hoverRow * cellHeight);
					SolidBrush^ highlightBrush = gcnew SolidBrush(Color::FromArgb(80, 0, 255, 180));
					e->Graphics->FillRectangle(highlightBrush, hx, hy, (int)cellWidth, (int)cellHeight);
					delete highlightBrush;
				}
				else if (trashRect.Contains(currentMousePos))
				{
					SolidBrush^ trashBrush = gcnew SolidBrush(Color::FromArgb(90, 255, 60, 60));
					e->Graphics->FillEllipse(trashBrush, trashRect);
					delete trashBrush;
				}

				Image^ dragImg = GetComponentImage(draggedItemType, false);
				if (dragImg != nullptr)
				{
					int dragW = (int)(cellWidth * 0.72);
					int dragH = (int)(cellHeight * 0.72);
					e->Graphics->DrawImage(
						dragImg,
						currentMousePos.X - dragW / 2,
						currentMousePos.Y - dragH / 2,
						dragW,
						dragH
					);
				}
			}
		}

	protected:
		~MyForm()
		{
			if (gameImage != nullptr)
				gameImage->Image = nullptr;
			delete startScreenImage;
			delete levelMenuImage;
			delete instructionsImage;
			delete boardImage;
			delete oneStarImage;
			delete twoStarImage;
			delete threeStarImage;

			if (components)
			{
				delete components;
			}
		}

	private:
		System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			this->components = gcnew System::ComponentModel::Container();
			this->Size = System::Drawing::Size(1280, 720);
			this->Text = L"ABCircuit";
			this->Padding = System::Windows::Forms::Padding(0);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
		}
#pragma endregion
	};
}