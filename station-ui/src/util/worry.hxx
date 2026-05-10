#pragma once

#ifndef WORRY_ABOUT_IT
#define WORRY_ABOUT_IT 1
#endif

#ifdef WORRY_ABOUT_IT
#define WORRYING_ABOUT_IT public:
#else
#define WORRYING_ABOUT_IT private:
#endif