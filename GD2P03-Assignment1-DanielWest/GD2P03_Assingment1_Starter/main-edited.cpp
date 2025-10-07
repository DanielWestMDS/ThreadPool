#define NOMINMAX
#include "CThreadPool.h"
#include <SFML/Graphics.hpp>
#include <vector>

int g_iCurrentImage = 0;
int g_iTotalImages = 0;
int g_iLoadedImages = 0;

// vec to keep track of image data
//std::vector<sf::Texture> g_AllImages;

// Example task function
sf::Texture taskFunction(CDownloader _downloader, const char* _urls, int task_id)
{
	std::string imageData;
	sf::Texture newTexture;
	_downloader.Download(_urls, imageData);//download the image
	newTexture.loadFromMemory(imageData.c_str(), imageData.length());
	return newTexture;
}

int main()
{
	// main window
	sf::RenderWindow window(sf::VideoMode(800, 600), "GD2P03 Assignment 1");

	//
	//
	// PUT LOADING IMAGE HERE
	//
	//

	//std::cout << "would you perchance prefer to possibly prescribe the program with a proposturously ponderous prospectus of images with 1 or the small list with 2?" << std::endl;
	//std::string input;
	//while (input != "1" || "2")
	//{
	//	std::cout << "Please wrot"
	//	std::cin >> input;
	//}

	// downloader class
	CDownloader downloader;
	downloader.Init();

	// download data to a string
	std::string data = "";
	// https://raw.githubusercontent.com/MDS-HugoA/TechLev/main/ImgListLarge.txt
	// https://raw.githubusercontent.com/MDS-HugoA/TechLev/main/ImgListSmall.txt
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

	/* -- Test pool -- */
	//CThreadPool pool;

	//for (int i = 0; i < g_iTotalImages; i++)
	//{
	//	std::string sImageData;
	//	CDownloader taskDownload;
	//	CTask* task = new CTask(taskDownload, urls[g_iCurrentImage].c_str(), g_iCurrentImage, std::ref(sImageData));
	//	//task->DoWork();
	//	//sImageData = task->GetImageData();

	//	pool.Submit(*task);
	//	printf("image %i pushed to work queue\n", i);
	//	g_iCurrentImage++;
	//}
	//printf("\n\n");

	////g_objectMap[i] = sImageData;

	//while (pool.GetTasksProcessed() < g_iTotalImages);
	const int num_threads = std::thread::hardware_concurrency();
	ThreadPool pool(num_threads);

	// Queue tasks
//int iNumTasks = 4;
//for (int i = 0; i < iNumTasks; i++)
//{
//	// Creating a unique pointer for a new CDownloader object
//	std::unique_ptr<CDownloader> downloaderPtr(new CDownloader());
//	// lambda
//	pool.Queue([&downloaderPtr, urls, i] { return taskFunction(*downloaderPtr, urls[i].c_str(), i); });
//}

//	int iCount = 0;

	// Retrieve results
//	std::vector<sf::Texture> results = pool.getResults();
//	g_AllImages = results;
//	g_iLoadedImages += results.size();
//	//for (const sf::Texture& result : results) 
	//{
	//	//std::cout << result << std::endl;
	//	//g_AllImages.push_back(result);
	//	g_AllImages.push_back(result);
	//	//iCount++;
	//}

	//pool.Stop();
//	printf("done\n");

	/* -- Test pool -- */

	//data = "";
//	downloader.Download(urls[g_iCurrentImage].c_str(), data);//download the image
//	sf::Texture txtr;
//	txtr.loadFromMemory(data.c_str(), data.length());
	sf::Sprite sprite;
///	sprite.setTexture(txtr);
//	sprite.setPosition(0, 0);

	//sf::Texture loadingTxtr;
	//sf::Sprite loadingSprite;
	//loadingTxtr.loadFromFile("Loading.png");
	//loadingSprite.setTexture(loadingTxtr);
	//loadingSprite.setPosition(0, 0);

	while (window.isOpen())
	{
		sf::Event winEvent;
		while (window.pollEvent(winEvent))
		{
			if (winEvent.type == sf::Event::Closed)
			{
				window.close();
			}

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
					int last_image = g_iCurrentImage + 10;
					if (last_image > g_iTotalImages)
						last_image = g_iTotalImages;

					int iNumTasks =  last_image - g_iLoadedImages;

					for (int i = 0; i < iNumTasks; i++)
					{
						// Creating a unique pointer for a new CDownloader object
						std::unique_ptr<CDownloader> downloaderPtr(new CDownloader());
						// offset urls by amount of loaded images
						int iOffset = i + g_iLoadedImages;
						// lambda
						pool.Queue([&downloaderPtr, urls, iOffset] { return taskFunction(*downloaderPtr, urls[iOffset].c_str(), iOffset); });
						printf("Queued image #%d: %s\n", iOffset, urls[iOffset].c_str() );
					}
					g_iLoadedImages += iNumTasks;

					sprite.setTexture(pool.getResult());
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

//		window.clear();
	//	window.draw(sprite);
		//window.display();
	}

	curl_global_cleanup();

	return 0;
}