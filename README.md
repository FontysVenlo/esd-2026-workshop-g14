# WebAssembly Workshop - group 14

GitHub link: https://github.com/FontysVenlo/esd-2026-workshop-g14

## Setup

1. Clone the repo.   
2. In the cloned repo - run `docker compose up -d`
3. Open one extra terminal - for a docker command line.   
4. In that terminal run `docker compose exec wasm bash` - this will get you to your docker container command line.
> By default it have mounted the files from the repo - so u can edit in on the host - and use docker only for compiling later   
> The docker also runs python server, so u can access the exercises websites on `http://localhost:8000`
5. Keep that terminal window open - we will use it throught this workshop


## Table of Contents
1. [Hello World Demo](./01_hello/)
2. [Exercise 2: QR code](./02_qrcode/)
3. [Exercise 3: Video Blur](./03_blur/)
