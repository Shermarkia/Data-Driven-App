# Country Facts

A C++ and openFrameworks prototype for the CodeLab II Data Driven App. Enter a full country name to look up its capital, population and currencies using REST Countries v5. Press Enter or click Search. Backspace removes the last character. Delete clears the search and result.

## Run on Windows

1. Install the [openFrameworks Visual Studio package](https://openframeworks.cc/download/) and Visual Studio with the **Desktop development with C++** workload. Use your course version if it supports the openFrameworks 0.12.x HTTP request API.
2. Run the openFrameworks **Project Generator**. Create a project named `Country_Facts` under the openFrameworks installation's `apps/myApps` folder. Leave the addons list empty.
3. Copy the supplied `src` and `bin/data` contents into the generated project's matching folders. Run Project Generator again on that same project so Visual Studio picks up `CountryData.cpp` and `CountryData.h`.
4. Create an API key through [REST Countries](https://restcountries.com/sign-up). In Windows, open **Edit environment variables for your account** and add a user variable named `REST_COUNTRIES_API_KEY` with your own key as its value. Restart Visual Studio after setting it. Keep the key out of the source, GitHub and your recording.
5. Open the generated `.sln` file in Visual Studio and press **Ctrl+F5**.

## How the search works

Click **Search** or press **Enter** to send one request in the background. The app reads the key from `REST_COUNTRIES_API_KEY` and sends it in the Authorization header. The bundled `cacert.pem` lets libcurl verify the API server's certificate. Keep it in `bin/data` with the font.

The app limits its own traffic to 20 requests in any 10-second window and waits 10 seconds after a server rate-limit response. To check connectivity without using your quota, you can temporarily use the public demo key `rc_live_demo`. The app labels the result as a demo sample. Use your own key to check whether a particular country name matches.

## Checks to run

| Input or condition | Expected result |
| --- | --- |
| Japan | Country details appear, including Tokyo and Japanese yen |
| United Kingdom | The country name with spaces is accepted |
| Empty search | A prompt asks for a country name |
| Zzzland | A country-not-found message appears |
| Missing API key | The app asks you to set the environment variable |
| Invalid API key | A message asks you to check your API key setup |
| Internet disconnected | A connection error appears and you can retry |
| Demo key | A sample country card appears with a demo notice |
| A valid search after a failed search | The country card replaces the error |

Record your actual results after testing. The prototype uses full common names as listed by REST Countries. The app requests only the fields it displays.

## Source files

- `ofApp.cpp` draws the interface, handles user input and starts the HTTP request.
- `CountryRequest.cpp` sends the request over HTTPS using libcurl, which is included in the openFrameworks Windows package.
- `CountryData.cpp` validates the response and formats it for display.
- `main.cpp` opens the application window.

## References

- [REST Countries API and response fields](https://restcountries.com/docs/countries)
- [libcurl TLS certificate configuration](https://curl.se/libcurl/c/CURLOPT_CAINFO.html)
- [Mozilla CA bundle from curl](https://curl.se/docs/caextract.html), included with its MPL 2.0 licence in `bin/data`.
- [openFrameworks Visual Studio setup](https://openframeworks.cc/setup/vs/)
- DejaVu Sans is included with its licence in `bin/data`.

This prototype was generated with assistance from ChatGPT. The assignment asks you to acknowledge relevant AI use and cite sources. Develop and test your own changes, and use your own development notes and observations in the report and walkthrough.
