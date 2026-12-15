//! package: decorated single line

//! decorated single line
a = 1;

// plain single line
b = 2;

/// triple slash
c = 3;

//!no blank after the decoration: never an annotation
d = 4;

//no blank after the comment start: never an annotation
e = 5;

/*!
 * decorated multi-line, with a leading '*'
 */
f = 6;

/*
 * plain multi-line, with a leading '*'
 */
g = 7;

/**
 * Javadoc multi-line, with a leading '*'
 */
h = 8;

/*! decorated block */
i = 9;

/* plain block */
j = 10;

// plain comment before a decorated one: the nearest is the annotation
//! nearest
k = 11;

/*!
 * decorated function
 */
function fun(
  //! decorated parameter
  x,
  // plain parameter
  y,
  /** Javadoc block parameter */
  z
) = x+y+z;

/**
 * Javadoc module
 */
module mod(
  /*! decorated block parameter */
  p,
  /// triple slash parameter
  q
) {}
