#pragma once

namespace TicTacToeCpp {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	/// <summary>
	/// Summary for MyForm
	/// </summary>
	public ref class MyForm : public System::Windows::Forms::Form
	{
	private:
		enum class Screen { Start, LevelMenu, Gameplay };
		Screen currentScreen = Screen::Start;
		Image^ startScreenImage;
		Image^ levelMenuImage;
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

		// Component IDs:
		// 0 = Empty
		// 1 = Wire (placed by clicking on the 7x7 board, auto-connects/rotates)
		// 3 = Resistor (dragged from inventory)
		// 4 = Battery (dragged from inventory)
		// 5 = Lightbulb (dragged from inventory)
		array<int, 2>^ boardGrid;
		array<int, 2>^ sidebarGrid; // 5 rows x 2 cols inventory tray on the left

		// Drag-and-drop state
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

			// Initialize 7x7 board with default Battery (3,0) and Lightbulb (3,6)
			ResetBoard();


			// Populate the 5x2 left sidebar inventory ONLY with non-wire components
			sidebarGrid = gcnew array<int, 2>(5, 2);
			sidebarGrid[0, 0] = 3; // Resistor
			sidebarGrid[0, 1] = 4; // Battery
			sidebarGrid[1, 0] = 5; // Lightbulb

			gameImage = gcnew PictureBox();
			startScreenImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Start_Screen.png"));
			levelMenuImage = Image::FromFile(System::IO::Path::Combine(imgDir, L"Level_Screen.png"));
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
			levelAdvanceTimer->Tick += gcnew EventHandler(this, &MyForm::AdvanceToNextLevel);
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
			for (int level = 1; level <= 3; level++)
			{
				if (GetLevelButtonRect(level).Contains(position))
					return level;
			}
			return 0;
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
			levelAdvanceTimer->Stop();
			currentScreen = Screen::LevelMenu;
			isButtonPressed = false;
			gameImage->Cursor = Cursors::Default;
			gameImage->Image = levelMenuImage;
			this->Text = L"ABCircuit";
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

		// Helper: Reset the 7x7 board back to its initial state
		void ResetBoard()
		{
			boardGrid = gcnew array<int, 2>(7, 7);
			boardGrid[3, 0] = 4; // Default Battery
			boardGrid[3, 6] = 5; // Default Lightbulb
		}

		void ClearAll()
		{
			levelAdvanceTimer->Stop();
			isDragging = false;
			draggedFromBoard = false;
			draggedItemType = 0;
			dragSourceRow = -1;
			dragSourceCol = -1;

			ResetBoard();
			gameImage->Invalidate();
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

		void CheckLevelCompletion()
		{
			if (currentScreen == Screen::Gameplay && currentLevel < 3 && !levelAdvanceTimer->Enabled)
			{
				array<bool, 2>^ visited = gcnew array<bool, 2>(7, 7);
				if (CheckCircuit(visited))
					levelAdvanceTimer->Start();
			}
		}

		void AdvanceToNextLevel(Object^ sender, EventArgs^ e)
		{
			levelAdvanceTimer->Stop();
			array<bool, 2>^ visited = gcnew array<bool, 2>(7, 7);
			if (currentScreen != Screen::Gameplay || currentLevel >= 3 || !CheckCircuit(visited))
				return;

			OpenLevel(currentLevel + 1);
		}

		void OpenLevel(int level)
		{
			String^ fileName;
			if (level == 1)
				fileName = L"7x7_Board_Updated.png";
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
			ResetBoard();
			boardImage = nextBoard;
			gameImage->Image = boardImage;
			delete previousBoard;
			this->Text = String::Format(L"ABCircuit - Level {0}", currentLevel);
			gameImage->Invalidate();
		}

		// Helper: Get scaled coordinates for the 7x7 board, 2x5 sidebar tray, and red trash can
		void GetLayoutBounds(
			[System::Runtime::InteropServices::Out] System::Drawing::Rectangle% boardRect,
			[System::Runtime::InteropServices::Out] System::Drawing::Rectangle% sideRect,
			[System::Runtime::InteropServices::Out] System::Drawing::Rectangle% trashRect)
		{
			double scaleX = (double)gameImage->ClientSize.Width / gameImage->Image->Width;
			double scaleY = (double)gameImage->ClientSize.Height / gameImage->Image->Height;
			double scale = Math::Min(scaleX, scaleY);

			int displayedWidth = (int)(gameImage->Image->Width * scale);
			int displayedHeight = (int)(gameImage->Image->Height * scale);

			int offsetX = (gameImage->ClientSize.Width - displayedWidth) / 2;
			int offsetY = (gameImage->ClientSize.Height - displayedHeight) / 2;

			if (currentLevel >= 2)
			{
				boardRect = ScaleReferenceRect(563, 120, 896, 896);
				sideRect = ScaleReferenceRect(213, 248, 256, 640);
				trashRect = ScaleReferenceRect(1553, 134, 155, 159);
				return;
			}

			// Main 7x7 Grid bounds
			int bLeft = offsetX + (int)(725 * scale);
			int bRight = offsetX + (int)(1880 * scale);
			int bTop = offsetY + (int)(154 * scale);
			int bBottom = offsetY + (int)(1310 * scale);
			boardRect = System::Drawing::Rectangle(bLeft, bTop, bRight - bLeft, bBottom - bTop);

			// Left 2x5 Inventory Tray bounds (centered on the grey slots)
			int sLeft = offsetX + (int)(275 * scale);
			int sRight = offsetX + (int)(605 * scale);
			int sTop = offsetY + (int)(310 * scale);
			int sBottom = offsetY + (int)(1135 * scale);
			sideRect = System::Drawing::Rectangle(sLeft, sTop, sRight - sLeft, sBottom - sTop);

			// Top-right Red Trash Can bounds (aligned to the grey circle)
			int tLeft = offsetX + (int)(1890 * scale);
			int tTop = offsetY + (int)(155 * scale);
			int tSize = (int)(260 * scale);
			trashRect = System::Drawing::Rectangle(tLeft, tTop, tSize, tSize);
		}

		// Helper: Return the Image corresponding to a component ID
		Image^ GetComponentImage(int type, bool circuitComplete)
		{
			switch (type)
			{
			case 1: return wireImage;
			case 3: return resistorImage;
			case 4: return batteryImage;
			case 5: return circuitComplete ? lightOnImage : lightOffImage;
			default: return nullptr;
			}
		}

		// 1. MOUSE DOWN: Pick up an item from the 2x5 sidebar tray OR an existing component on the 7x7 board
		void GameImage_MouseDown(Object^ sender, MouseEventArgs^ e)
		{
			if (e->Button != System::Windows::Forms::MouseButtons::Left)
				return;

			if (currentScreen != Screen::Gameplay)
			{
				currentMousePos = e->Location;
				mouseDownPos = e->Location;
				isButtonPressed = currentScreen == Screen::Start
					? GetStartButtonRect().Contains(e->Location)
					: GetLevelButtonAt(e->Location) != 0;
				gameImage->Invalidate();
				return;
			}

			System::Drawing::Rectangle boardRect, sideRect, trashRect;
			GetLayoutBounds(boardRect, sideRect, trashRect);

			mouseDownPos = e->Location;
			currentMousePos = e->Location;

			// Check if clicked inside the 2x5 left sidebar inventory tray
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

			// Check if clicked on a draggable component (Resistor, Battery, Lightbulb) on the 7x7 board
			if (boardRect.Contains(e->Location))
			{
				int col = (e->X - boardRect.Left) * 7 / boardRect.Width;
				int row = (e->Y - boardRect.Top) * 7 / boardRect.Height;

				if (row >= 0 && row < 7 && col >= 0 && col < 7 && boardGrid[row, col] >= 3)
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

		// 2. MOUSE MOVE: Smoothly follow cursor
		void GameImage_MouseMove(Object^ sender, MouseEventArgs^ e)
		{
			if (currentScreen != Screen::Gameplay)
			{
				currentMousePos = e->Location;
				bool overButton = currentScreen == Screen::Start
					? GetStartButtonRect().Contains(e->Location)
					: GetLevelButtonAt(e->Location) != 0;
				gameImage->Cursor = overButton ? Cursors::Hand : Cursors::Default;
				gameImage->Invalidate();
				return;
			}

			gameImage->Cursor = !isDragging && IsOverBackButton(e->Location)
				? Cursors::Hand : Cursors::Default;

			if (isDragging)
			{
				currentMousePos = e->Location;
				gameImage->Invalidate();
			}
		}

		// 3. MOUSE UP: Drop dragged component, click trash can to reset, OR click board to toggle wires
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
					ShowLevelMenu();
				}
				else if (pressed && currentScreen == Screen::LevelMenu)
				{
					int selectedLevel = GetLevelButtonAt(e->Location);
					if (selectedLevel != 0 && selectedLevel == GetLevelButtonAt(mouseDownPos))
						OpenLevel(selectedLevel);
				}
				gameImage->Invalidate();
				return;
			}

			if (IsOverBackButton(mouseDownPos) && IsOverBackButton(e->Location))
			{
				ShowLevelMenu();
				return;
			}

			System::Drawing::Rectangle boardRect, sideRect, trashRect;
			GetLayoutBounds(boardRect, sideRect, trashRect);

			int moveDist = Math::Abs(e->X - mouseDownPos.X) + Math::Abs(e->Y - mouseDownPos.Y);
			bool wasClick = (moveDist < 6);

			// Handle quick clicks (Trash can reset OR board wire toggle)
			if (wasClick)
			{
				isDragging = false;
				draggedFromBoard = false;

				// Clicking the red trash can resets the whole board
				if (trashRect.Contains(e->Location))
				{
					ClearAll();
					return;
				}

				// Clicking a board cell toggles a standard wire
				if (boardRect.Contains(e->Location))
				{
					int col = (e->X - boardRect.Left) * 7 / boardRect.Width;
					int row = (e->Y - boardRect.Top) * 7 / boardRect.Height;

					if (!IsBlocked(row, col) && boardGrid[row, col] == 0)
						boardGrid[row, col] = 1;
					else if (boardGrid[row, col] == 1)
						boardGrid[row, col] = 0;
				}
				gameImage->Invalidate();
				CheckLevelCompletion();
				return;
			}

			// Handle Drag-and-Drop release for inventory components
			if (isDragging)
			{
				if (boardRect.Contains(e->Location))
				{
					int targetCol = (e->X - boardRect.Left) * 7 / boardRect.Width;
					int targetRow = (e->Y - boardRect.Top) * 7 / boardRect.Height;

					if (targetRow >= 0 && targetRow < 7 && targetCol >= 0 && targetCol < 7 &&
						!IsBlocked(targetRow, targetCol))
					{
						// Clear old cell if dragged from another square on the board
						if (draggedFromBoard && dragSourceRow >= 0 && dragSourceCol >= 0)
						{
							boardGrid[dragSourceRow, dragSourceCol] = 0;
						}

						// Keep only one Battery (4) or Lightbulb (5) on the board when placing a new one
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
					// Dragged Resistor (3) onto trash can or off board -> delete it
					if (draggedFromBoard && dragSourceRow >= 0 && dragSourceCol >= 0)
					{
						if (draggedItemType == 3)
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
				CheckLevelCompletion();
			}
		}

		// Helper: Check if a cell has a conductive component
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
				else
					for (int level = 1; level <= 3; level++)
						DrawButtonHover(e->Graphics, GetLevelButtonRect(level));
				return;
			}

			System::Drawing::Rectangle boardRect, sideRect, trashRect;
			GetLayoutBounds(boardRect, sideRect, trashRect);

			double cellWidth = (double)boardRect.Width / 7.0;
			double cellHeight = (double)boardRect.Height / 7.0;

			// 1. DRAW ITEMS INSIDE THE 2x5 SIDEBAR TRAY (Resistor, Battery, Lightbulb)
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

			// 2. Check the circuit and record the cells used by the score.
			array<bool, 2>^ visited = gcnew array<bool, 2>(7, 7);
			bool circuitComplete = CheckCircuit(visited);

			// 3. DRAW ALL COMPONENTS ON THE 7x7 BOARD
			int markerWidth = (int)(cellWidth * 0.65);
			int markerHeight = (int)(cellHeight * 0.65);
			int totalValue = 0;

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

					if (visited[row, column] && (itemType == 1 || itemType == 3)) {
						totalValue += Math::Abs(row - 3) + 1;
					}

					int x = (int)(boardRect.Left + column * cellWidth + (cellWidth - markerWidth) / 2);
					int y = (int)(boardRect.Top + row * cellHeight + (cellHeight - markerHeight) / 2);

					// Standard Wire (1) uses automatic corner/vertical rotation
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
						// Resistor (3), Battery (4), or Lightbulb (5)
						Image^ img = GetComponentImage(itemType, circuitComplete);
						if (img != nullptr)
						{
							e->Graphics->DrawImage(img, x, y, markerWidth, markerHeight);
						}
					}
				}
			}

			// 4. DRAW HOVER HIGHLIGHT & FLOATING DRAGGED PIECE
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

			//5. CALCULATE & DRAW OPTIMIZATION SCORE IN BOTTOM-RIGHT PILL
			if (currentLevel == 1 && circuitComplete) {
				String^ resultText;
				if (totalValue <= 5)
				{
					resultText = L"Perfect Optimization!";
				}
				else if (totalValue <= 24)
				{
					resultText = L"Mostly Optimal!";
				}
				else
				{
					resultText = L"Not Optimal.";
				}

				double scaleX = (double)gameImage->ClientSize.Width / gameImage->Image->Width;
				double scaleY = (double)gameImage->ClientSize.Height / gameImage->Image->Height;
				double scale = Math::Min(scaleX, scaleY);
				int offsetX = (gameImage->ClientSize.Width - (int)(gameImage->Image->Width * scale)) / 2;
				int offsetY = (gameImage->ClientSize.Height - (int)(gameImage->Image->Height * scale)) / 2;

				//Score Text Placement
				RectangleF pillRect(
					offsetX + (float)(2045 * scale),
					offsetY + (float)(1205 * scale),
					(float)(315 * scale),
					(float)(140 * scale)
				);
				System::Drawing::Font^ resultFont = gcnew System::Drawing::Font(L"Consolas",
					Math::Max(8.0f, (float)(22 * scale)),
					FontStyle::Bold
				);

				StringFormat^ format = gcnew StringFormat();
				format->Alignment = StringAlignment::Center;
				format->LineAlignment = StringAlignment::Center;

				e->Graphics->DrawString(
					resultText,
					resultFont,
					Brushes::Black,
					pillRect,
					format
				);

				delete resultFont;
				delete format;
			}
		}

	protected:
		~MyForm()
		{
			if (gameImage != nullptr)
				gameImage->Image = nullptr;
			delete startScreenImage;
			delete levelMenuImage;
			delete boardImage;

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
