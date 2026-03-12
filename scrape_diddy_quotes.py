from playwright.sync_api import sync_playwright
import time

BASE_URL = "https://quotefancy.com/puff-daddy-quotes"
OUTPUT_FILE = "diddy_quotes.txt"

def scrape_quotes():
    quotes = []
    page_num = 1

    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True)
        page = browser.new_page(
            user_agent="Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                       "AppleWebKit/537.36 (KHTML, like Gecko) "
                       "Chrome/122.0.0.0 Safari/537.36"
        )

        while True:
            url = BASE_URL if page_num == 1 else f"{BASE_URL}/page/{page_num}"
            print(f"Scraping page {page_num}: {url}")

            try:
                page.goto(url, wait_until="networkidle", timeout=30000)
            except Exception as e:
                print(f"  Failed to load page {page_num}: {e}")
                break

            time.sleep(2)

            elements = page.query_selector_all("h2")
            page_quotes = []
            for el in elements:
                text = el.inner_text().strip().strip('\u201c\u201d\u2018\u2019"\'')
                if text and len(text) > 20:
                    page_quotes.append(text)

            if not page_quotes:
                print(f"  No quotes found on page {page_num} — stopping.")
                break

            quotes.extend(page_quotes)
            if len(quotes) >= 70:
                quotes = quotes[:70]
                print(f"  Reached 70 quotes — stopping.")
                break

            print(f"  Got {len(page_quotes)} quotes (total: {len(quotes)})")
            page_num += 1
            time.sleep(1.5)

        browser.close()

    return quotes

def save(quotes):
    with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
        for q in quotes:
            f.write(q + "\n")
    print(f"\nSaved {len(quotes)} quotes → {OUTPUT_FILE}")

if __name__ == "__main__":
    print("Starting Playwright Diddy quote scraper...\n")
    quotes = scrape_quotes()
    if quotes:
        save(quotes)
        print("\nFirst 5 quotes:")
        for q in quotes[:5]:
            print(f"  - {q}")
    else:
        print("No quotes scraped.")
