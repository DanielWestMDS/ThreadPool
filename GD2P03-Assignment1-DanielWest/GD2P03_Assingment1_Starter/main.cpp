// Bachelor of Software Engineering
// Media Design School
// Auckland
// New Zealand
//
// (c) Media Design School
//
// File Name : main.cpp
// Description : main(). creates a window to display images and handles input
// Author : Daniel West
// Mail : daniel.west@mds.ac.nz

#define NOMINMAX
#include "CThreadPool.h"
#include <SFML/Graphics.hpp>
#include <vector>

int g_iCurrentImage = 0;
int g_iTotalImages = 0;
int g_iLoadedImages = 0;

// vec to keep track of image data
std::vector<sf::Texture> g_AllImages;

// function passed into thread pool which dowloads an image to a texture
sf::Texture taskFunction(CDownloader _downloader, const char* _urls, int task_id)
{
	std::string imageData;
	sf::Texture newTexture;
	_downloader.Download(_urls, imageData);//download the image
	newTexture.loadFromMemory(imageData.c_str(), imageData.length());
	printf("image #%d: loaded\n", task_id);
	return newTexture;
}

int main()
{
	// choose which list to download
	std::cout << "would you perchance prefer to possibly prescribe the program with a proposturously ponderous prospectus of images with 1 or the small list with 2?" << std::endl;
	std::string input;
	sf::err().rdbuf(NULL);
	bool correctInput = false;
	while (!correctInput)
	{
		std::cout << "Please write 1 or 2" << std::endl;
		std::cin >> input;
		std::cout << input[0];
		if (input[0] == '1' || input[0] == '2')
		{
			correctInput = true;
		}
	}

	// downloader class
	CDownloader downloader;
	downloader.Init();

	// download data to a string
	std::string data = "";
	// https://raw.githubusercontent.com/MDS-HugoA/TechLev/main/ImgListLarge.txt
	// https://raw.githubusercontent.com/MDS-HugoA/TechLev/main/ImgListSmall.txt

	if (input[0] == '1')
	{
		if (downloader.Download(
			"https://raw.githubusercontent.com/MDS-HugoA/TechLev/main/ImgListLarge.txt",
			data))
		{
			std::cout << data << "\n";
			printf("data length: %zd\n", data.length());
		}
		else
		{
			printf("data failed to download");
		}
	}
	else
	{
		if (downloader.Download(
			"https://raw.githubusercontent.com/MDS-HugoA/TechLev/main/ImgListSmall.txt",
			data))
		{
			std::cout << data << "\n";
			printf("data length: %zd\n", data.length());
		}
		else
		{
			printf("data failed to download");
		}
	}

	// main window
	sf::RenderWindow window(sf::VideoMode(800, 600), "GD2P03 Assignment 1");

	//split the urls
	size_t pos = 0;
	size_t oldPos = 0;
	// urls is a vector containing the urls as strings
	std::vector<std::string> urls;
	while (pos != std::string::npos)
	{
		pos = data.find('\n', oldPos);
		if (oldPos < data.length())
		{
			urls.push_back(data.substr(oldPos, pos - oldPos));
			printf("url [%zd] : %s\n", urls.size() - 1, urls[urls.size() - 1].c_str());
			oldPos = pos + 1;
		}
	}

	// set total images
	g_iTotalImages = urls.size();

	//while (pool.GetTasksProcessed() < g_iTotalImages);
	const int num_threads = std::thread::hardware_concurrency();
	//ThreadPool* pool = new ThreadPool(num_threads);
	CThreadPool pool(num_threads);

	// Queue tasks
	int iNumTasks = 4;
	for (int i = 0; i < iNumTasks; i++)
	{
		// Creating a unique pointer for a new CDownloader object
		std::unique_ptr<CDownloader> downloaderPtr(new CDownloader());
		// lambda
		pool.Queue([&downloaderPtr, urls, i] { return taskFunction(*downloaderPtr, urls[i].c_str(), i); });
	}

	int iCount = 0;

	// Retrieve results
	std::vector<sf::Texture> results = pool.getResults();
	g_AllImages = results;
	g_iLoadedImages += results.size();

	printf("done\n");

	// hold the image being displayed
	sf::Texture txtr;
	sf::Sprite sprite;

	sf::Texture loadingTxtr;
	sf::Sprite loadingSprite;
	loadingTxtr.loadFromFile("Loading.png");
	loadingSprite.setTexture(loadingTxtr);
	loadingSprite.setPosition(0, 0);

	while (window.isOpen())
	{
		sf::Event winEvent;
		while (window.pollEvent(winEvent))
		{
			//if (winEvent.type == sf::Event::Closed)
			//{
			//	window.close();
			//}

			// take screenshot if s is clicked
			if (winEvent.type == sf::Event::KeyPressed && winEvent.key.code == sf::Keyboard::S)
			{
				sf::Texture screenshot;
				screenshot.create(window.getSize().x, window.getSize().y);
				screenshot.update(window);
				// copy image to file
				if (screenshot.copyToImage().saveToFile("screenshot.png"))
				{
					std::cout << "Screenshot saved!" << std::endl;
				}
				else
				{
					// error message
					std::cerr << "Failed to save screenshot!" << std::endl;
				}
			}

			// iterate image if mouse clicked
			if (winEvent.type == sf::Event::MouseButtonReleased)
			{
				if (winEvent.mouseButton.button == sf::Mouse::Left)
				{
					// load next set of images
					int iLastImage = g_iCurrentImage + 10;
					if (iLastImage > g_iTotalImages)
					{
						iLastImage = g_iTotalImages;
					}

					int iNumTasks = iLastImage - g_iLoadedImages;

					for (int i = 0; i < iNumTasks; i++)
					{
						// Creating a unique pointer for a new CDownloader object
						std::unique_ptr<CDownloader> downloaderPtr(new CDownloader());
						// offset urls by amount of loaded images
						int iOffset = i + g_iLoadedImages;
						// lambda
						pool.Queue([&downloaderPtr, urls, iOffset] { return taskFunction(*downloaderPtr, urls[iOffset].c_str(), iOffset); });
						printf("Queued image #%d: %s\n", iOffset, urls[iOffset].c_str());
					}
					g_iLoadedImages += iNumTasks;

					txtr = pool.getResult();
					sprite.setTexture(txtr);
					sprite.setPosition(0, 0);

					// display image
					window.clear();
					window.draw(sprite);
					window.display();
					printf("Displayed image #%d\n", g_iCurrentImage);
					g_iCurrentImage++;
				}
			}
		}

		window.clear();
		window.draw(sprite);
		window.display();
	}

	curl_global_cleanup();

	return 0;
}